// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
/* Cut a buffer off, or fill it up with zeros. */
static int ccoup_resize_buf(struct ccoup_buf *b, size_t len)
{
    static const char zeros[4096];
    while (b->len < len) {
        size_t n = len - b->len < sizeof zeros ? len - b->len : sizeof zeros;
        int rc = ccoup_buf_add(b, zeros, n);
        if (rc)
            return rc;
    }
    b->len = len;
    if (b->data)
        b->data[len] = '\0';
    return 0;
}
