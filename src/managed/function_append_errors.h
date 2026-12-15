// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_n_save_errors.h"
#include "ccoup/global_save_errors.h"
#include "ccoup/struct_buf.h"
#include "function_buf_printf.h"
#include "function_file_state.h"
/* Append "// ccoup error" lines for a file, if it has not changed since. */
static int append_errors(struct buf *out, const char *path)
{
    int rc = 0;
    for (size_t i = 0; i < n_save_errors; i++) {
        if (strcmp(save_errors[i].path, path) != 0 ||
            save_errors[i].state != file_state(path))
            continue;
        for (const char *s = save_errors[i].text; !rc && *s; s += *s == '\n') {
            size_t n = strcspn(s, "\n");
            rc = buf_printf(out, "// ccoup error %.*s\n", (int)n, s);
            s += n;
        }
    }
    return rc;
}
