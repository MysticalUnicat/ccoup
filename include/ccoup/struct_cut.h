// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_cut_range.h"
/* The declarations of an unmanaged file, to take some out for a promotion. */
struct cut {
    const char *type, *name; /* what is promoted */
    struct cut_range *v;
    size_t n, cap;
    int rc;
};
