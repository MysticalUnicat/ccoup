// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_add_enums.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_fit_query.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_list_modules.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_query_hash.h"
/* Find the query that a view was made from by its hash, as the name in query may have
 * been replaced to rename something. Returns 1 if found, 0 if there is none and reason says
 * why, or a negative errno. */
static int ccoup_find_query(char query[NAME_MAX + 1], const char *hash, struct ccoup_buf *reason) {
  char got[9], type[NAME_MAX + 1];
  ccoup_query_hash(got, query);
  if (strcmp(got, hash) == 0) {
    return 1;
  }
  snprintf(type, sizeof type, "%.*s", (int)strcspn(query, " ") + 1, query);
  char **modules = NULL;
  size_t n_modules = 0, cap = 0;
  int rc = ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap), found = 0;
  for (size_t i = 0; !rc && !found && i < n_modules; i++) {
    found = ccoup_fit_query(query, type, modules[i], hash);
  }
  ccoup_free_strings(modules, n_modules);
  /* Most are managed, and finding the others takes time. */
  for (int all = 0; !rc && !found && all < 2; all++) {
    struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
    rc = ccoup_load_graph(&g, !all);
    if (!rc && !all) {
      ccoup_add_enums(&g.names);
      rc = g.names.rc;
    }
    for (size_t i = 0; !rc && !found && i < g.n; i++) {
      found = g.v[i].name && ccoup_fit_query(query, type, g.v[i].name, hash);
    }
    for (size_t i = 0; !rc && !found && i < g.names.n_symbols; i++) {
      found = ccoup_fit_query(query, type, g.names.symbols[i].name, hash);
    }
    ccoup_free_graph(&g);
  }
  if (!rc && !found) {
    ccoup_buf_printf(reason, "nothing in the project has a name that fits the end of the first line: "
                             "that line was changed, or the name is gone\n");
  }
  return rc ? rc : found;
}
