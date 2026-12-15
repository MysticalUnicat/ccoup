// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_namespaces.h"
#include "ccoup/global_type_names.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_entry.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "function_add_use.h"
#include "function_include_line.h"
#include "function_include_path.h"
#include "function_namespace_of.h"
/* Count the managed headers a file includes as used. This is for code with
 * errors, which hide the names in it; saving has kept its #include lines. */
static void add_include_uses(struct entry *e, const struct buf *text)
{
    const char *s = text->data, *end = s + text->len, *name;
    char include[512], path[PATH_MAX], symbol[NAME_MAX + 1];
    while (s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        if (include_line(include, sizeof include, s, next) && include[0] == '"') {
            include_path(path, sizeof path, include);
            int ns = namespace_of(strrchr(path, '/') + 1, &name);
            snprintf(symbol, sizeof symbol, "%.*s", ns < 0 ? 0 : (int)strcspn(name, "."),
                     ns < 0 ? "" : name);
            for (int i = 0; ns >= 0 && i < C2MIR_DECL_ENUMERATOR; i++)
                if (strncmp(type_names[i], namespaces[ns], strlen(type_names[i])) == 0)
                    add_use(e, type_names[i], symbol, path, 0);
        }
        s = next;
    }
}
