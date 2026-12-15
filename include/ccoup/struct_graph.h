// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_node.h"
/* All declarations of the project, and how to find out what they use. */
struct graph {
    struct node *v;
    size_t n, cap;
    size_t *hits; /* from find_use() */
    size_t n_hits, cap_hits;
    struct include_list names;
    int rc;
};
