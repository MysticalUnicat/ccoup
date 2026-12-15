// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_namespaces.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_decl.h"
#include "function_append_decl_text.h"
#include "function_buf_str.h"
#include "function_read_file.h"
/* Append "// ccoup <type> <name>" and the declaration's text. */
static int append_decl(struct buf *out, const struct decl *d)
{
    const char *ns = namespaces[d->ns];
    const char *name = strrchr(d->path, '/') + 1 + strlen(ns);
    char line[PATH_MAX + 64];
    struct buf text = {0};

    snprintf(line, sizeof line, "\n// ccoup %.*s %.*s\n",
             (int)strlen(ns) - 1, ns, (int)(strrchr(name, '.') - name), name);
    int rc = read_file(&text, root_fd, d->path);
    if (!rc)
        rc = buf_str(out, line);
    if (!rc)
        rc = append_decl_text(out, text.data, text.len);
    if (!rc && out->data[out->len - 1] != '\n')
        rc = buf_str(out, "\n");
    free(text.data);
    return rc;
}
