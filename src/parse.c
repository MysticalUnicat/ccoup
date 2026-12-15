#include "parse.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "c2mir/c2mir.h"

struct request {
    const char *path;
    parsed_decl_fn *fn;
    void *arg;
};

static const char *const type_names[] = {
    [C2MIR_DECL_STRUCT] = "struct",   [C2MIR_DECL_UNION] = "union",
    [C2MIR_DECL_ENUM] = "enum",       [C2MIR_DECL_TYPEDEF] = "typedef",
    [C2MIR_DECL_GLOBAL] = "global",   [C2MIR_DECL_FUNCTION] = "function",
};

static void on_declaration(void *arg, const struct c2mir_decl *d)
{
    struct request *r = arg;
    if (strcmp(d->fname, r->path) != 0)
        return; /* from an included file */
    struct parsed_decl out = {
        .type = type_names[d->kind],
        .name = d->name,
        .first_line = d->first_line,
        .last_line = d->last_line,
        .is_definition = d->definition_p,
        .is_static = d->static_p,
    };
    r->fn(r->arg, &out);
}

static void discard(void *arg, const char *text, size_t len)
{
    (void)arg, (void)text, (void)len;
}

static int next_char(void *f) { return getc(f); }

int parse_file(const char *project, const char *file, int quiet,
               parsed_decl_fn *fn, parsed_dep_fn *dep, void *arg)
{
    /* The include path a Ccoup project is compiled with. */
    char path[PATH_MAX], include[PATH_MAX], managed[PATH_MAX];
    if (snprintf(path, sizeof path, "%s/%s", project, file) >= PATH_MAX ||
        snprintf(include, sizeof include, "%s/include", project) >= PATH_MAX ||
        snprintf(managed, sizeof managed, "%s/src/managed", project) >= PATH_MAX)
        return -ENAMETOOLONG;
    const char *dirs[] = {include, managed};

    FILE *f = fopen(path, "r");
    if (!f)
        return -errno;
    if (dep)
        dep(arg, path);
    struct request r = {path, fn, arg};
    /* With no output at all, c2mir would not count errors either. */
    struct c2m_output errors = {.file = quiet ? NULL : stderr,
                                .callback = quiet ? discard : NULL};
    struct c2mir_options options = {
        .message_output = &errors,
        .ignore_warnings_p = 1,
        .syntax_only_p = 1,
        .include_dirs = dirs,
        .include_dirs_num = 2,
        .deplist = dep,
        .deplist_user_data = arg,
        .declaration = on_declaration,
        .declaration_user_data = &r,
    };
    MIR_context_t ctx = MIR_init();
    c2mir_init(ctx);
    int ok = c2mir_compile(ctx, &options, next_char, f, path, NULL);
    c2mir_finish(ctx);
    MIR_finish(ctx);
    int read_error = ferror(f);
    fclose(f);
    return read_error ? -EIO : !ok;
}
