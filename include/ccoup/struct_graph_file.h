// ccoup
#pragma once
#include "ccoup/struct_graph.h"
/* For add_unmanaged_node(). */
struct graph_file {
    struct graph *graph;
    const char *path;
};
