// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_range.h"
#include "ccoup/struct_view.h"
struct unmanaged {
    const char *prefix;
    struct view *view;
    struct range *v;   /* in the file being scanned */
    size_t n_v, cap;
    int rc;
};
