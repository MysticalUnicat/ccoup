// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_cut_range.h"
/* The declarations of an unmanaged file, to take some out for a promotion. */
struct ccoup_cut {
    const char *type, *name; /* what is promoted */
    struct ccoup_cut_range *v;
    size_t n, cap;
    int rc;
};
