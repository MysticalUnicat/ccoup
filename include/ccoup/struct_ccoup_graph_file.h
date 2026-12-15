// ccoup
#pragma once
#include "ccoup/struct_ccoup_graph.h"
/* For ccoup_add_unmanaged_node(). */
struct ccoup_graph_file {
    struct ccoup_graph *graph;
    const char *path;
};
