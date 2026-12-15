// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_graph_file.h"
#include "ccoup/struct_node.h"
#include "ccoup/struct_parsed_decl.h"
#include "function_add_node.h"
static void add_unmanaged_node(void *arg, const struct parsed_decl *d)
{
    const struct graph_file *f = arg;
    if (d->name && (d->is_definition || strcmp(d->type, "enumerator") == 0))
        add_node(f->graph, &(struct node){
            .path = (char *)f->path, .type = (char *)d->type, .name = (char *)d->name,
            .ns = -1, .first = d->first_line, .last = d->last_line,
            .is_static = d->is_static,
        });
}
