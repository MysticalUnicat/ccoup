// ccoup
#pragma once
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
static int buf_printf(struct buf *b, const char *format, ...)
{
    char *s;
    va_list ap;
    va_start(ap, format);
    int n = vasprintf(&s, format, ap);
    va_end(ap);
    if (n < 0)
        return -ENOMEM;
    int rc = buf_add(b, s, (size_t)n);
    free(s);
    return rc;
}
