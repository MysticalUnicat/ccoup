// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_change.h"
/* Everything a save is going to do, worked out before any file is touched. */
struct change_list {
    struct change *v;
    size_t n, cap;
};
