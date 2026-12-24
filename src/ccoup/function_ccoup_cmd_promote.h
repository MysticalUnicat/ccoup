// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_blocker.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_find_blockers.h"
#include "function_ccoup_free_blockers.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_is_unmanaged_decl.h"
#include "function_ccoup_list_modules.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_print_causes.h"
#include "function_ccoup_promote.h"
#include "function_ccoup_promote_all.h"
/* Without a type, list the declarations that can be promoted, and tell what blocks the
 * rest. With is_all, promote all that can be. module may be NULL if there is only one. */
static int ccoup_cmd_promote(const char *type, const char *name, const char *module, int is_all) {
  struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
  int rc = is_all ? 0 : ccoup_load_graph(&g, 0), n = 0, n_all = 0;
  if (!rc && (type || is_all)) {
    char **modules = NULL;
    size_t n_modules = 0, cap = 0;
    rc = ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap);
    if (!rc && !module && n_modules != 1) {
      fprintf(stderr, "say which module to move %s\n", is_all ? "them to, after the project" : "it to, after the name");
      rc = 1;
    }
    int is_known = !module;
    for (size_t i = 0; i < n_modules; i++) {
      is_known |= !strcmp(modules[i], module ? module : "");
    }
    if (!rc && is_all && !is_known) { /* for a single one, the plan tells this */
      fprintf(stderr, "there is no module %s; make the directory src/%s first\n", module, module);
      rc = 1;
    }
    if (!rc && is_all) {
      rc = ccoup_promote_all(module ? module : modules[0]);
    } else if (!rc) {
      rc = ccoup_promote(&g, type, name, module ? module : modules[0]);
    }
    ccoup_free_strings(modules, n_modules);
    ccoup_free_graph(&g);
    return rc != 0;
  }
  struct ccoup_blocker *blockers = rc ? NULL : calloc(g.n + 1, sizeof *blockers);
  if (!rc) {
    rc = blockers ? ccoup_find_blockers(&g, NULL, blockers) : -ENOMEM;
  }
  for (size_t i = 0; !rc && i < g.n; i++) {
    const struct ccoup_node *x = &g.v[i];
    if (!ccoup_is_unmanaged_decl(x)) {
      continue;
    }
    n_all++;
    if (!blockers[i].is_blocked) {
      printf("%s %s %s:%d\n", x->type, x->name, x->path, x->first);
      n++;
    }
  }
  if (!rc) {
    fprintf(stderr, "%d of %d unmanaged declarations can be promoted\n", n, n_all);
    rc = ccoup_print_causes(&g, blockers);
  }
  if (rc) {
    fprintf(stderr, "%s\n", strerror(-rc));
  }
  ccoup_free_blockers(blockers, g.n);
  ccoup_free_graph(&g);
  return rc ? 1 : 0;
}
