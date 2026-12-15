// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_node.h"
/* All declarations of the project, and how to find out what they use. */
struct ccoup_graph {
    struct ccoup_node *v;
    size_t n, cap;
    size_t *hits; /* from ccoup_find_use() */
    size_t n_hits, cap_hits;
    struct ccoup_include_list names;
    int rc;
};
