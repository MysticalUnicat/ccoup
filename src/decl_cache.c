#define _GNU_SOURCE
#include "decl_cache.h"
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

struct dep { /* a file that was read, and how it looked then */
    char *path;
    struct stat st;
};

struct entry {
    struct entry *next;
    char *file;
    struct parsed_decl *decls;
    size_t n_decls, cap_decls;
    struct dep *deps;
    size_t n_deps, cap_deps;
    int result;       /* of parse_file */
    int out_of_memory;
    struct timespec parsed;
};

static struct entry *entries;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* Make room for one more element. */
static int grow(void **v, size_t n, size_t *cap, size_t size)
{
    if (n < *cap)
        return 1;
    size_t new_cap = *cap ? *cap * 2 : 8;
    void *p = realloc(*v, new_cap * size);
    if (!p)
        return 0;
    *v = p;
    *cap = new_cap;
    return 1;
}

static void clear(struct entry *e)
{
    for (size_t i = 0; i < e->n_decls; i++)
        free((char *)e->decls[i].name);
    for (size_t i = 0; i < e->n_deps; i++)
        free(e->deps[i].path);
    e->n_decls = e->n_deps = 0;
    e->out_of_memory = 0;
}

static void add_decl(void *arg, const struct parsed_decl *d)
{
    struct entry *e = arg;
    struct parsed_decl copy = *d;
    if (d->name && !(copy.name = strdup(d->name))) {
        e->out_of_memory = 1;
    } else if (!grow((void **)&e->decls, e->n_decls, &e->cap_decls, sizeof copy)) {
        free((char *)copy.name);
        e->out_of_memory = 1;
    } else {
        e->decls[e->n_decls++] = copy;
    }
}

static void add_dep(void *arg, const char *path)
{
    struct entry *e = arg;
    struct dep d = {.path = strdup(path)};
    if (!d.path || !grow((void **)&e->deps, e->n_deps, &e->cap_deps, sizeof d)) {
        free(d.path);
        e->out_of_memory = 1;
        return;
    }
    if (stat(path, &d.st) != 0)
        memset(&d.st, 0, sizeof d.st); /* matches nothing: parse again */
    e->deps[e->n_deps++] = d;
}

static double seconds(struct timespec a, struct timespec b)
{
    return (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) / 1e9;
}

static int is_current(const struct entry *e)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    /* A missing header may have turned up, which no dependency shows. */
    if (e->result && (seconds(e->parsed, now) > 2 || seconds(e->parsed, now) < 0))
        return 0;
    for (size_t i = 0; i < e->n_deps; i++) {
        const struct stat *a = &e->deps[i].st;
        struct stat b;
        if (stat(e->deps[i].path, &b) != 0 || a->st_ino != b.st_ino ||
            a->st_dev != b.st_dev || a->st_size != b.st_size ||
            seconds(a->st_mtim, b.st_mtim) != 0 ||
            seconds(a->st_ctim, b.st_ctim) != 0)
            return 0;
        /* Timestamps are coarse, so a change just after one this recent
         * could go unseen. */
        if (seconds(a->st_ctim, e->parsed) < 0.05)
            return 0;
    }
    return e->n_deps > 0;
}

int cached_decls(const char *project, const char *file, parsed_decl_fn *fn,
                 void *arg)
{
    int rc;
    pthread_mutex_lock(&lock);
    struct entry *e = entries;
    while (e && strcmp(e->file, file) != 0)
        e = e->next;
    if (!e) {
        e = calloc(1, sizeof *e);
        if (!e || !(e->file = strdup(file))) {
            free(e);
            pthread_mutex_unlock(&lock);
            return -ENOMEM;
        }
        e->next = entries;
        entries = e;
    }
    if (!is_current(e)) {
        clear(e);
        clock_gettime(CLOCK_REALTIME, &e->parsed);
        e->result = parse_file(project, file, 1, add_decl, add_dep, e);
    }
    rc = e->result;
    if (e->out_of_memory) {
        clear(e);
        rc = -ENOMEM;
    }
    for (size_t i = 0; i < e->n_decls; i++)
        fn(arg, &e->decls[i]);
    pthread_mutex_unlock(&lock);
    return rc;
}
