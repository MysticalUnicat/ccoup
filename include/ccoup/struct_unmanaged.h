// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_range.h"
struct unmanaged {
    const char *prefix;
    struct buf text;   /* what the view shows */
    size_t n;          /* declarations in text */
    struct range *v;   /* in the file being scanned */
    size_t n_v, cap;
    int rc;
};
