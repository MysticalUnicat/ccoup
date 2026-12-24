// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_can_promote.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_is_unmanaged_decl.h"
#include "function_ccoup_keep_old.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_refuse.h"
#include "function_ccoup_try_promotion.h"
/* Promote the first unmanaged declaration that can be, after the first *at. *at then counts
 * those before it. Returns 1 if there was one, 0 if not. *n_all is set to how many there are.
 * Adds those that the trial run refuses to refused, and what was in the files to old. */
static int ccoup_promote_next(const char *module, size_t *at, size_t *n_all, struct ccoup_change_list *refused,
                              struct ccoup_change_list *old) {
  struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
  size_t n = 0;
  int is_done = 0, rc = ccoup_load_graph(&g, 0);
  *n_all = 0;
  for (size_t i = 0; i < g.n; i++) {
    *n_all += (size_t)ccoup_is_unmanaged_decl(&g.v[i]);
  }
  for (size_t i = 0; !rc && i < g.n; i++) {
    const struct ccoup_node *x = &g.v[i], *first;
    struct ccoup_change_list plan = {0};
    struct ccoup_buf why = {0};
    if (is_done || !ccoup_is_unmanaged_decl(x) || n++ < *at) {
      continue;
    }
    if (ccoup_can_promote(&g, x, &why, &first)) {
      why.len = 0;
      rc = ccoup_try_promotion(x, module, &plan, &why);
      if (rc && (why.len || rc == -EINVAL)) {
        rc = ccoup_refuse(refused, x, &why);
      } else {
        if (!rc) {
          rc = ccoup_keep_old(old, &plan);
        }
        if (!rc) {
          rc = ccoup_apply_changes(ccoup_root_fd, &plan);
        }
        is_done = !rc;
        if (rc) {
          fprintf(stderr, "cannot promote %s %s: %s\n", x->type, x->name, strerror(-rc));
        }
      }
    }
    *at += !is_done;
    rc = rc ? rc : g.rc;
    ccoup_free_change_list(&plan);
    free(why.data);
  }
  ccoup_free_graph(&g);
  return rc ? rc : is_done;
}
