// ccoup
#include "ccoup/function_ccoup_parse_file.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "ccoup/struct_ccoup_request.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "../unmanaged/mir/mir.h"
#include "function_ccoup_add_message.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_discard.h"
#include "function_ccoup_next_char.h"
#include "function_ccoup_on_declaration.h"
#include "function_ccoup_on_free_name.h"
#include "function_ccoup_on_reference.h"
#include "function_ccoup_read_file.h"
int ccoup_parse_file(const char *project, const char *file,
                     const struct ccoup_parse_options *options)
{
    /* The include path a Ccoup project is compiled with. */
    char path[PATH_MAX], include[PATH_MAX], managed[PATH_MAX];
    if (snprintf(path, sizeof path, "%s/%s", project, file) >= PATH_MAX ||
        snprintf(include, sizeof include, "%s/include", project) >= PATH_MAX ||
        snprintf(managed, sizeof managed, "%s/src/managed", project) >= PATH_MAX)
        return -ENAMETOOLONG;
    const char *dirs[] = {include, managed};

    if (options->dep)
        options->dep(options->arg, path);
    struct ccoup_buf text = {0};
    int rc = ccoup_buf_str(&text, ""); /* not NULL, even for an empty file */
    if (!rc)
        rc = options->text ? ccoup_buf_str(&text, options->text)
                           : ccoup_read_file(&text, AT_FDCWD, path);
    struct c2mir_macro_command *macros =
        calloc(options->n_defines + 1, sizeof *macros);
    if (!macros && !rc)
        rc = -ENOMEM;
    for (size_t i = 0; !rc && i < options->n_defines; i++) {
        const char *s = options->defines[i];
        size_t n = strcspn(s, "=");
        macros[i].def_p = 1;
        macros[i].name = strndup(s, n);
        macros[i].def = s[n] ? s + n + 1 : "1";
        if (!macros[i].name)
            rc = -ENOMEM;
    }
    if (!rc) {
        struct ccoup_request r = {path, text.data, options};
        /* With no output at all, c2mir would not count errors either. */
        struct c2m_output errors = {.file = options->quiet || options->errors
                                                ? NULL : stderr,
                                    .callback = options->errors ? ccoup_add_message
                                                : options->quiet ? ccoup_discard : NULL,
                                    .callback_user_data = options->errors};
        struct c2mir_options mir_options = {
            .message_output = &errors,
            .ignore_warnings_p = 1,
            .syntax_only_p = !options->ref,
            .check_only_p = 1,
            .macro_commands = macros,
            .macro_commands_num = options->n_defines,
            .include_dirs = dirs,
            .include_dirs_num = 2,
            .deplist = options->dep,
            .deplist_user_data = options->arg,
            .declaration = options->decl ? ccoup_on_declaration : NULL,
            .declaration_user_data = &r,
            .reference = options->ref || options->free_name ? ccoup_on_reference : NULL,
            .reference_user_data = &r,
            .free_name = options->free_name ? ccoup_on_free_name : NULL,
            .free_name_user_data = &r,
            .typedef_name_p = options->is_typedef,
            .typedef_name_user_data = options->arg,
        };
        const char *s = text.data;
        MIR_context_t ctx = MIR_init();
        c2mir_init(ctx);
        rc = !c2mir_compile(ctx, &mir_options, ccoup_next_char, &s, path, NULL);
        c2mir_finish(ctx);
        MIR_finish(ctx);
    }
    for (size_t i = 0; macros && i < options->n_defines; i++)
        free((char *)macros[i].name);
    free(macros);
    free(text.data);
    return rc;
}
