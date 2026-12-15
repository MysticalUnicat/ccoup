// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_n_save_errors.h"
#include "ccoup/global_ccoup_save_errors.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_file_state.h"
/* Append "// ccoup error" lines for a file, if it has not changed since. */
static int ccoup_append_errors(struct ccoup_buf *out, const char *path)
{
    int rc = 0;
    for (size_t i = 0; i < ccoup_n_save_errors; i++) {
        if (strcmp(ccoup_save_errors[i].path, path) != 0 ||
            ccoup_save_errors[i].state != ccoup_file_state(path))
            continue;
        for (const char *s = ccoup_save_errors[i].text; !rc && *s; s += *s == '\n') {
            size_t n = strcspn(s, "\n");
            rc = ccoup_buf_printf(out, "// ccoup error %.*s\n", (int)n, s);
            s += n;
        }
    }
    return rc;
}
