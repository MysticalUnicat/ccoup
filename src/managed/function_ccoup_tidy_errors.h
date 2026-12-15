// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_printf.h"
/* Turn MIR's messages about a file into "line <n>: <message>" lines. */
static int ccoup_tidy_errors(struct ccoup_buf *out, const char *messages,
                             const char *path)
{
    int rc = 0;
    size_t n = strlen(path);
    while (!rc && messages && *messages) {
        size_t len = strcspn(messages, "\n");
        char *line = strndup(messages, len), *s = line ? strstr(line, path) : NULL;
        int number, column, end = 0;
        if (!line)
            return -ENOMEM;
        if (s && sscanf(s + n, ":%d:%d: %n", &number, &column, &end) == 2 && end)
            rc = ccoup_buf_printf(out, "line %d: %s\n", number, s + n + end);
        else if (*line)
            rc = ccoup_buf_printf(out, "%s\n", line);
        free(line);
        messages += len + (messages[len] == '\n');
    }
    return rc;
}
