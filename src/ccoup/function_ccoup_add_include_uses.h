// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_namespaces.h"
#include "ccoup/global_ccoup_type_names.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_entry.h"
#include "unmanaged/mir/c2mir/c2mir.h"
#include "function_ccoup_add_use.h"
#include "function_ccoup_include_line.h"
#include "function_ccoup_include_path.h"
#include "function_ccoup_namespace_of.h"
/* Count the managed headers a file includes as used. This is for code with
 * errors, which hide the names in it; saving has kept its #include lines. */
static void ccoup_add_include_uses(struct ccoup_entry *e, const struct ccoup_buf *text)
{
    const char *s = text->data, *end = s + text->len, *name;
    char include[512], path[PATH_MAX], symbol[NAME_MAX + 1];
    while (s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        if (ccoup_include_line(include, sizeof include, s, next) && include[0] == '"') {
            ccoup_include_path(path, sizeof path, e->names, include);
            int ns = ccoup_namespace_of(strrchr(path, '/') + 1, &name);
            snprintf(symbol, sizeof symbol, "%.*s", ns < 0 ? 0 : (int)strcspn(name, "."),
                     ns < 0 ? "" : name);
            for (int i = 0; ns >= 0 && i < C2MIR_DECL_ENUMERATOR; i++)
                if (strncmp(ccoup_type_names[i], ccoup_namespaces[ns],
                            strlen(ccoup_type_names[i])) == 0)
                    ccoup_add_use(e, ccoup_type_names[i], symbol, path, 0);
        }
        s = next;
    }
}
