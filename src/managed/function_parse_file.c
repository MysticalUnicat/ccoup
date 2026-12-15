// ccoup
#include "ccoup/function_parse_file.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include "ccoup/struct_request.h"
#include "ccoup/typedef_parsed_decl_fn.h"
#include "ccoup/typedef_parsed_dep_fn.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "function_discard.h"
#include "function_next_char.h"
#include "function_on_declaration.h"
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
