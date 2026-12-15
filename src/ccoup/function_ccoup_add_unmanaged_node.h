// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_graph_file.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "function_ccoup_add_node.h"
static void ccoup_add_unmanaged_node(void *arg, const struct ccoup_parsed_decl *d) {
  const struct ccoup_graph_file *f = arg;
  if (d->name && (d->is_definition || strcmp(d->type, "enumerator") == 0)) {
    ccoup_add_node(f->graph, &(struct ccoup_node){
                               .path = (char *)f->path,
                               .type = (char *)d->type,
                               .name = (char *)d->name,
                               .ns = -1,
                               .first = d->first_line,
                               .last = d->last_line,
                               .is_static = d->is_static,
                             });
  }
}
