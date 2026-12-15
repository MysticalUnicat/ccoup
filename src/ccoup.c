/*
 * Ccoup, piece 1: a FUSE view of a "naked" Ccoup project.
 *
 *   ccoup <project-dir> <mountpoint> [fuse options]
 *   ccoup decls <project-dir> <file>   list the declarations in a file
 *
 * Every real file and directory of the project is passed through as is.
 * One virtual tree is added on top:
 *
 *   /query/prefix/<prefix>.c   every managed declaration whose name starts
 *                              with <prefix>, concatenated (read only)
 *
 * A declaration lives in a file named <namespace>_<name>.<ext>, where the
 * namespace is struct, enum, function, global or typedef. Declarations are
 * found in include/<project_name>/ and src/managed/. Their file names are
 * trusted; files under src/unmanaged/ are parsed to find what they define.
 */
#define FUSE_USE_VERSION 31
#define _GNU_SOURCE
#include <fuse.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "decl_cache.h"
#include "parse.h"

static int root_fd = -1;

static const char *const namespaces[] = {
    "struct_", "enum_", "typedef_", "global_", "function_",
};
#define N_NAMESPACES (sizeof namespaces / sizeof *namespaces)

/* ---------- small helpers ---------- */

/* FUSE paths start with '/'; turn them into paths relative to root_fd. */
static const char *rel(const char *path)
{
    while (*path == '/')
        path++;
    return *path ? path : ".";
}

struct buf {
    char *data;
    size_t len, cap;
};

static int buf_add(struct buf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 4096;
        while (cap < b->len + n + 1)
            cap *= 2;
        char *d = realloc(b->data, cap);
        if (!d)
            return -ENOMEM;
        b->data = d;
        b->cap = cap;
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
    return 0;
}

static int buf_str(struct buf *b, const char *s) { return buf_add(b, s, strlen(s)); }

/* Index of the namespace a file name starts with, or -1. */
static int namespace_of(const char *fname, const char **name)
{
    for (size_t i = 0; i < N_NAMESPACES; i++) {
        size_t n = strlen(namespaces[i]);
        if (strncmp(fname, namespaces[i], n) == 0) {
            *name = fname + n;
            return (int)i;
        }
    }
    return -1;
}

/* Functions and globals are defined in src/managed/; their files under
 * include/ only hold forward declarations, which views never show. */
static int is_forward(int ns, int in_src)
{
    return !in_src && (strcmp(namespaces[ns], "function_") == 0 ||
                       strcmp(namespaces[ns], "global_") == 0);
}

/* ---------- declaration scan ---------- */

struct decl {
    char path[PATH_MAX]; /* relative to project root */
    int ns;              /* index into namespaces */
    int where;           /* 0 include/, 1 src/managed *.h, 2 src/managed *.c */
};

struct decls {
    struct decl *v;
    size_t n, cap;
};

static int scan_dir(struct decls *out, const char *dir, int in_src,
                    const char *prefix)
{
    int fd = openat(root_fd, dir, O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return 0; /* missing directory: nothing to scan */
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    struct dirent *e;
    while ((e = readdir(d))) {
        const char *name, *dot = strrchr(e->d_name, '.');
        int ns = namespace_of(e->d_name, &name);
        if (ns < 0 || !dot || (strcmp(dot, ".c") && strcmp(dot, ".h")))
            continue;
        if (is_forward(ns, in_src))
            continue;
        if (strncasecmp(name, prefix, strlen(prefix)) != 0)
            continue;
        if (out->n == out->cap) {
            size_t cap = out->cap ? out->cap * 2 : 32;
            struct decl *v = realloc(out->v, cap * sizeof *v);
            if (!v) {
                closedir(d);
                return -ENOMEM;
            }
            out->v = v;
            out->cap = cap;
        }
        struct decl *x = &out->v[out->n++];
        snprintf(x->path, sizeof x->path, "%s/%s", dir, e->d_name);
        x->ns = ns;
        x->where = !in_src ? 0 : strcmp(dot, ".h") == 0 ? 1 : 2;
    }
    closedir(d);
    return 0;
}

/* Headers first, then managed .h (static functions), then .c; inside each
 * group by namespace order, then by name. */
static int decl_cmp(const void *a, const void *b)
{
    const struct decl *x = a, *y = b;
    if (x->where != y->where)
        return x->where - y->where;
    if (x->ns != y->ns)
        return x->ns - y->ns;
    return strcmp(x->path, y->path);
}

/* Skip spaces and tabs. */
static const char *skip_ws(const char *s, const char *end)
{
    while (s < end && (*s == ' ' || *s == '\t'))
        s++;
    return s;
}

/* If s starts with word (as a whole word), return what follows, else NULL. */
static const char *skip_word(const char *s, const char *end, const char *word)
{
    size_t n = strlen(word);
    if ((size_t)(end - s) < n || memcmp(s, word, n) != 0)
        return NULL;
    s += n;
    if (s < end && (isalnum((unsigned char)*s) || *s == '_'))
        return NULL;
    return s;
}

static int is_blank(const char *s, const char *end)
{
    while (s < end && isspace((unsigned char)*s))
        s++;
    return s == end;
}

/* Lines that only matter to the file on disk and are left out of views:
 * #include, #pragma once, and "// ccoup" with no directive after it. */
static int is_hidden_line(const char *s, const char *end)
{
    const char *p;
    s = skip_ws(s, end);
    if (s < end && *s == '#') {
        s = skip_ws(s + 1, end);
        if (skip_word(s, end, "include"))
            return 1;
        p = skip_word(s, end, "pragma");
        p = p ? skip_word(skip_ws(p, end), end, "once") : NULL;
        return p && is_blank(p, end);
    }
    if (end - s < 2 || s[0] != '/' || s[1] != '/')
        return 0;
    p = skip_word(skip_ws(s + 2, end), end, "ccoup");
    return p && is_blank(p, end);
}

/* Whether a block comment is open after this line, given whether one was
 * open before it. Skips over strings, character constants and // comments. */
static int comment_after(const char *s, const char *end, int open)
{
    char quote = 0;
    for (; s < end; s++) {
        char next = s + 1 < end ? s[1] : 0;
        if (open) {
            if (*s == '*' && next == '/') {
                open = 0;
                s++;
            }
        } else if (quote) {
            if (*s == '\\')
                s++;
            else if (*s == quote)
                quote = 0;
        } else if (*s == '"' || *s == '\'') {
            quote = *s;
        } else if (*s == '/' && next == '/') {
            break;
        } else if (*s == '/' && next == '*') {
            open = 1;
            s++;
        }
    }
    return open;
}

/* Append a declaration file's text without its hidden lines, and without
 * the blank lines left at the top. */
static int append_decl_text(struct buf *out, const char *s, size_t len)
{
    const char *end = s + len;
    int in_comment = 0, started = 0, rc = 0;
    while (!rc && s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        int hide = !in_comment &&
                   (is_hidden_line(s, next) || (!started && is_blank(s, next)));
        in_comment = comment_after(s, next, in_comment);
        if (!hide) {
            started = 1;
            rc = buf_add(out, s, (size_t)(next - s));
        }
        s = next;
    }
    return rc;
}

static int read_file(struct buf *b, const char *path)
{
    int fd = openat(root_fd, path, O_RDONLY);
    if (fd < 0)
        return -errno;
    char tmp[8192];
    ssize_t n;
    int rc = 0;
    while ((n = read(fd, tmp, sizeof tmp)) > 0)
        if ((rc = buf_add(b, tmp, (size_t)n)))
            break;
    if (n < 0)
        rc = -errno;
    close(fd);
    return rc;
}

/* Append "// ccoup <type> <name>" and the declaration's text. */
static int append_decl(struct buf *out, const struct decl *d)
{
    const char *ns = namespaces[d->ns];
    const char *name = strrchr(d->path, '/') + 1 + strlen(ns);
    char line[PATH_MAX + 64];
    struct buf text = {0};

    snprintf(line, sizeof line, "\n// ccoup %.*s %.*s\n",
             (int)strlen(ns) - 1, ns, (int)(strrchr(name, '.') - name), name);
    int rc = read_file(&text, d->path);
    if (!rc)
        rc = buf_str(out, line);
    if (!rc)
        rc = append_decl_text(out, text.data, text.len);
    if (!rc && out->data[out->len - 1] != '\n')
        rc = buf_str(out, "\n");
    free(text.data);
    return rc;
}

/* ---------- unmanaged code ---------- */

#define UNMANAGED "src/unmanaged"

/* Lines of an unmanaged file that define one or more matching names. */
struct range {
    const char *type;
    int first, last;
};

struct unmanaged {
    const char *prefix;
    struct buf text;   /* what the view shows */
    size_t n;          /* declarations in text */
    struct range *v;   /* in the file being scanned */
    size_t n_v, cap;
    int rc;
};

static void on_unmanaged_decl(void *arg, const struct parsed_decl *d)
{
    struct unmanaged *u = arg;
    if (u->rc || !d->is_definition || !d->name ||
        strncasecmp(d->name, u->prefix, strlen(u->prefix)) != 0)
        return;
    /* `int a, b;` is shown once. Declarations arrive in file order. */
    if (u->n_v && u->v[u->n_v - 1].first == d->first_line &&
        u->v[u->n_v - 1].last == d->last_line)
        return;
    if (u->n_v == u->cap) {
        size_t cap = u->cap ? u->cap * 2 : 16;
        struct range *v = realloc(u->v, cap * sizeof *v);
        if (!v) {
            u->rc = -ENOMEM;
            return;
        }
        u->v = v;
        u->cap = cap;
    }
    u->v[u->n_v++] = (struct range){d->type, d->first_line, d->last_line};
}

/* Append lines first to last (from 1) of text. */
static int append_lines(struct buf *out, const struct buf *text, int first, int last)
{
    const char *s = text->data, *end = s + text->len, *start = end;
    for (int line = 1; s < end && line <= last; line++) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        if (line == first)
            start = s;
        s = nl ? nl + 1 : end;
    }
    int rc = start < s ? buf_add(out, start, (size_t)(s - start)) : 0;
    if (!rc && out->data[out->len - 1] != '\n')
        rc = buf_str(out, "\n");
    return rc;
}

/* path is relative to the project root. */
static int scan_unmanaged_file(struct unmanaged *u, const char *path)
{
    const char *shown = path + strlen(UNMANAGED "/");
    char project[64], line[3 * PATH_MAX];
    struct buf text = {0};

    /* Through root_fd, so this works even when mounted over the project. */
    snprintf(project, sizeof project, "/proc/self/fd/%d", root_fd);
    u->n_v = 0;
    int bad = cached_decls(project, path, on_unmanaged_decl, u);
    int rc = u->rc;
    if (!rc && bad) {
        snprintf(line, sizeof line, "\n// ccoup unparsed %s\n", shown);
        rc = buf_str(&u->text, line);
    }
    if (!rc && u->n_v)
        rc = read_file(&text, path);
    for (size_t i = 0; !rc && i < u->n_v; i++) {
        const struct range *r = &u->v[i];
        snprintf(line, sizeof line, "\n// ccoup unmanaged %s %s:%d-%s:%d\n",
                 r->type, shown, r->first, shown, r->last);
        if (!(rc = buf_str(&u->text, line)))
            rc = append_lines(&u->text, &text, r->first, r->last);
        u->n++;
    }
    free(text.data);
    return rc;
}

/* Scan every .c and .h under dir, in name order. */
static int scan_unmanaged_dir(struct unmanaged *u, const char *dir)
{
    struct dirent **list;
    int n = scandirat(root_fd, dir, &list, NULL, alphasort), rc = 0;
    if (n < 0)
        return errno == ENOENT ? 0 : -errno;
    for (int i = 0; i < n; i++) {
        const char *name = list[i]->d_name, *dot = strrchr(name, '.');
        char path[PATH_MAX];
        struct stat st;
        if (!rc && name[0] != '.' &&
            snprintf(path, sizeof path, "%s/%s", dir, name) < PATH_MAX &&
            fstatat(root_fd, path, &st, AT_SYMLINK_NOFOLLOW) == 0) {
            if (S_ISDIR(st.st_mode))
                rc = scan_unmanaged_dir(u, path);
            else if (S_ISREG(st.st_mode) && dot &&
                     (!strcmp(dot, ".c") || !strcmp(dot, ".h")))
                rc = scan_unmanaged_file(u, path);
        }
        free(list[i]);
    }
    free(list);
    return rc;
}

/* Build the text of /query/prefix/<prefix>.c. */
static int render_prefix(const char *prefix, struct buf *out)
{
    struct decls ds = {0};
    struct unmanaged u = {.prefix = prefix};
    int rc = 0;

    /* include/<project_name>/ for every project name directory */
    int fd = openat(root_fd, "include", O_RDONLY | O_DIRECTORY);
    if (fd >= 0) {
        DIR *d = fdopendir(fd);
        struct dirent *e;
        while (d && !rc && (e = readdir(d))) {
            if (e->d_name[0] == '.')
                continue;
            char sub[PATH_MAX];
            struct stat st;
            snprintf(sub, sizeof sub, "include/%s", e->d_name);
            if (fstatat(root_fd, sub, &st, 0) == 0 && S_ISDIR(st.st_mode))
                rc = scan_dir(&ds, sub, 0, prefix);
        }
        if (d)
            closedir(d);
        else
            close(fd);
    }
    if (!rc)
        rc = scan_dir(&ds, "src/managed", 1, prefix);
    if (!rc)
        rc = scan_unmanaged_dir(&u, UNMANAGED);
    if (!rc && ds.n)
        qsort(ds.v, ds.n, sizeof *ds.v, decl_cmp);

    char line[PATH_MAX + 64];
    snprintf(line, sizeof line, "// ccoup query: prefix %s (%zu declarations)\n",
             prefix, ds.n + u.n);
    if (!rc)
        rc = buf_str(out, line);
    for (size_t i = 0; !rc && i < ds.n; i++)
        rc = append_decl(out, &ds.v[i]);
    if (!rc && u.text.len)
        rc = buf_add(out, u.text.data, u.text.len);
    free(u.text.data);
    free(u.v);
    free(ds.v);
    return rc;
}

/* ---------- virtual paths ---------- */

enum vkind { V_NONE, V_QUERY, V_QUERY_PREFIX, V_PREFIX_FILE };

/* For V_PREFIX_FILE, copies the prefix into prefix[]. */
static enum vkind virtual_kind(const char *path, char *prefix, size_t size)
{
    if (strcmp(path, "/query") == 0)
        return V_QUERY;
    if (strcmp(path, "/query/prefix") == 0)
        return V_QUERY_PREFIX;
    const char *base = "/query/prefix/";
    if (strncmp(path, base, strlen(base)) != 0)
        return V_NONE;
    const char *p = path + strlen(base);
    size_t n = strlen(p);
    if (n < 3 || strcmp(p + n - 2, ".c") != 0 || strchr(p, '/') || n - 2 >= size)
        return V_NONE;
    memcpy(prefix, p, n - 2);
    prefix[n - 2] = '\0';
    return V_PREFIX_FILE;
}

static int is_under_query(const char *path)
{
    return strcmp(path, "/query") == 0 || strncmp(path, "/query/", 7) == 0;
}

/* ---------- FUSE operations ---------- */

static void *cc_init(struct fuse_conn_info *conn, struct fuse_config *cfg)
{
    (void)conn;
    cfg->use_ino = 0;
    cfg->kernel_cache = 0;
    cfg->attr_timeout = 0;    /* query output changes with the tree */
    cfg->entry_timeout = 0;
    cfg->negative_timeout = 0;
    return NULL;
}

static int cc_getattr(const char *path, struct stat *st, struct fuse_file_info *fi)
{
    (void)fi;
    char prefix[NAME_MAX + 1];
    switch (virtual_kind(path, prefix, sizeof prefix)) {
    case V_QUERY:
    case V_QUERY_PREFIX:
        memset(st, 0, sizeof *st);
        st->st_mode = S_IFDIR | 0555;
        st->st_nlink = 2;
        st->st_uid = getuid();
        st->st_gid = getgid();
        return 0;
    case V_PREFIX_FILE: {
        struct buf b = {0};
        int rc = render_prefix(prefix, &b);
        free(b.data);
        if (rc)
            return rc;
        memset(st, 0, sizeof *st);
        st->st_mode = S_IFREG | 0444;
        st->st_nlink = 1;
        st->st_size = (off_t)b.len;
        st->st_uid = getuid();
        st->st_gid = getgid();
        clock_gettime(CLOCK_REALTIME, &st->st_mtim);
        st->st_ctim = st->st_atim = st->st_mtim;
        return 0;
    }
    case V_NONE:
        if (is_under_query(path))
            return -ENOENT;
        break;
    }
    return fstatat(root_fd, rel(path), st, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
}

static int cc_readdir(const char *path, void *dbuf, fuse_fill_dir_t fill,
                      off_t off, struct fuse_file_info *fi,
                      enum fuse_readdir_flags flags)
{
    (void)off; (void)fi; (void)flags;
    char prefix[NAME_MAX + 1];
    switch (virtual_kind(path, prefix, sizeof prefix)) {
    case V_QUERY:
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        fill(dbuf, "prefix", NULL, 0, 0);
        return 0;
    case V_QUERY_PREFIX: /* any prefix works; nothing to list */
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        return 0;
    case V_PREFIX_FILE:
        return -ENOTDIR;
    case V_NONE:
        if (is_under_query(path))
            return -ENOENT;
        break;
    }
    int fd = openat(root_fd, rel(path), O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return -errno;
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    int root = strcmp(path, "/") == 0, saw_query = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (root && strcmp(e->d_name, "query") == 0)
            saw_query = 1;
        fill(dbuf, e->d_name, NULL, 0, 0);
    }
    closedir(d);
    if (root && !saw_query)
        fill(dbuf, "query", NULL, 0, 0);
    return 0;
}

static int cc_open(const char *path, struct fuse_file_info *fi)
{
    char prefix[NAME_MAX + 1];
    enum vkind k = virtual_kind(path, prefix, sizeof prefix);
    if (k == V_PREFIX_FILE) {
        if ((fi->flags & O_ACCMODE) != O_RDONLY)
            return -EROFS;
        struct buf *b = calloc(1, sizeof *b);
        if (!b)
            return -ENOMEM;
        int rc = render_prefix(prefix, b);
        if (rc) {
            free(b->data);
            free(b);
            return rc;
        }
        fi->fh = (uint64_t)(uintptr_t)b;
        fi->direct_io = 1;
        return 0;
    }
    if (is_under_query(path))
        return k == V_NONE ? -ENOENT : -EISDIR;
    int fd = openat(root_fd, rel(path), fi->flags & ~O_CREAT);
    if (fd < 0)
        return -errno;
    fi->fh = (uint64_t)fd;
    return 0;
}

static int cc_create(const char *path, mode_t mode, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return -EROFS;
    int fd = openat(root_fd, rel(path), fi->flags | O_CREAT, mode);
    if (fd < 0)
        return -errno;
    fi->fh = (uint64_t)fd;
    return 0;
}

static int cc_read(const char *path, char *out, size_t size, off_t off,
                   struct fuse_file_info *fi)
{
    if (is_under_query(path)) {
        struct buf *b = (struct buf *)(uintptr_t)fi->fh;
        if ((size_t)off >= b->len)
            return 0;
        if (size > b->len - (size_t)off)
            size = b->len - (size_t)off;
        memcpy(out, b->data + off, size);
        return (int)size;
    }
    ssize_t n = pread((int)fi->fh, out, size, off);
    return n < 0 ? -errno : (int)n;
}

static int cc_write(const char *path, const char *in, size_t size, off_t off,
                    struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return -EROFS;
    ssize_t n = pwrite((int)fi->fh, in, size, off);
    return n < 0 ? -errno : (int)n;
}

static int cc_release(const char *path, struct fuse_file_info *fi)
{
    if (is_under_query(path)) {
        struct buf *b = (struct buf *)(uintptr_t)fi->fh;
        free(b->data);
        free(b);
    } else {
        close((int)fi->fh);
    }
    return 0;
}

static int cc_fsync(const char *path, int datasync, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return 0;
    return (datasync ? fdatasync((int)fi->fh) : fsync((int)fi->fh)) ? -errno : 0;
}

#define RO_GUARD(p) do { if (is_under_query(p)) return -EROFS; } while (0)

static int cc_truncate(const char *path, off_t size, struct fuse_file_info *fi)
{
    RO_GUARD(path);
    if (fi)
        return ftruncate((int)fi->fh, size) ? -errno : 0;
    int fd = openat(root_fd, rel(path), O_WRONLY);
    if (fd < 0)
        return -errno;
    int rc = ftruncate(fd, size) ? -errno : 0;
    close(fd);
    return rc;
}

static int cc_mkdir(const char *path, mode_t mode)
{
    RO_GUARD(path);
    return mkdirat(root_fd, rel(path), mode) ? -errno : 0;
}

static int cc_unlink(const char *path)
{
    RO_GUARD(path);
    return unlinkat(root_fd, rel(path), 0) ? -errno : 0;
}

static int cc_rmdir(const char *path)
{
    RO_GUARD(path);
    return unlinkat(root_fd, rel(path), AT_REMOVEDIR) ? -errno : 0;
}

static int cc_rename(const char *from, const char *to, unsigned int flags)
{
    RO_GUARD(from);
    RO_GUARD(to);
    if (flags)
        return -EINVAL;
    return renameat(root_fd, rel(from), root_fd, rel(to)) ? -errno : 0;
}

static int cc_chmod(const char *path, mode_t mode, struct fuse_file_info *fi)
{
    (void)fi;
    RO_GUARD(path);
    return fchmodat(root_fd, rel(path), mode, 0) ? -errno : 0;
}

static int cc_utimens(const char *path, const struct timespec tv[2],
                      struct fuse_file_info *fi)
{
    (void)fi;
    RO_GUARD(path);
    return utimensat(root_fd, rel(path), tv, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
}

static int cc_symlink(const char *target, const char *path)
{
    RO_GUARD(path);
    return symlinkat(target, root_fd, rel(path)) ? -errno : 0;
}

static int cc_readlink(const char *path, char *out, size_t size)
{
    if (is_under_query(path))
        return -EINVAL;
    ssize_t n = readlinkat(root_fd, rel(path), out, size - 1);
    if (n < 0)
        return -errno;
    out[n] = '\0';
    return 0;
}

static const struct fuse_operations ops = {
    .init = cc_init,
    .getattr = cc_getattr,
    .readdir = cc_readdir,
    .open = cc_open,
    .create = cc_create,
    .read = cc_read,
    .write = cc_write,
    .release = cc_release,
    .fsync = cc_fsync,
    .truncate = cc_truncate,
    .mkdir = cc_mkdir,
    .unlink = cc_unlink,
    .rmdir = cc_rmdir,
    .rename = cc_rename,
    .chmod = cc_chmod,
    .utimens = cc_utimens,
    .symlink = cc_symlink,
    .readlink = cc_readlink,
};

/* ---------- command line ---------- */

static void print_decl(void *arg, const struct parsed_decl *d)
{
    (void)arg;
    printf("%s %s %d-%d %s%s\n", d->type, d->name ? d->name : "(unnamed)",
           d->first_line, d->last_line,
           d->is_definition ? "definition" : "forward",
           d->is_static ? " static" : "");
}

static int cmd_decls(const char *project, const char *file)
{
    int rc = parse_file(project, file, 0, print_decl, NULL, NULL);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    return rc ? 1 : 0;
}

int main(int argc, char *argv[])
{
    int decls = argc > 1 && strcmp(argv[1], "decls") == 0;
    if (decls ? argc != 4 : argc < 3) {
        fprintf(stderr,
                "usage: %s <project-dir> <mountpoint> [fuse options]\n"
                "       %s decls <project-dir> <file>\n",
                argv[0], argv[0]);
        return 2;
    }
    if (decls)
        return cmd_decls(argv[2], argv[3]);
    root_fd = open(argv[1], O_RDONLY | O_DIRECTORY);
    if (root_fd < 0) {
        perror(argv[1]);
        return 1;
    }
    /* Drop the project dir from argv; the rest goes to FUSE. */
    argv[1] = argv[0];
    return fuse_main(argc - 1, argv + 1, &ops, NULL);
}
