// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
/* Cut a buffer off, or fill it up with zeros. */
static int resize_buf(struct buf *b, size_t len)
{
    static const char zeros[4096];
    while (b->len < len) {
        size_t n = len - b->len < sizeof zeros ? len - b->len : sizeof zeros;
        int rc = buf_add(b, zeros, n);
        if (rc)
            return rc;
    }
    b->len = len;
    if (b->data)
        b->data[len] = '\0';
    return 0;
}
