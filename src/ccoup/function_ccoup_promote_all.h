// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_blocker.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_append_differences.h"
#include "function_ccoup_find_blockers.h"
#include "function_ccoup_free_blockers.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_print_causes.h"
#include "function_ccoup_promote_next.h"
/* Promote all that can be, one after another, since each can make others possible. Print the
 * files that are different then, and what blocks the rest. Returns the exit status. */
static int ccoup_promote_all(const char *module) {
  struct ccoup_change_list old = {0}, refused = {0};
  struct ccoup_buf report = {0};
  size_t n = 0, n_before = 0, n_all = 0;
  int rc;
  do { /* what was refused can be possible after others */
    size_t at = 0;
    n_before = n;
    ccoup_free_change_list(&refused);
    while ((rc = ccoup_promote_next(module, &at, &n_all, &refused, &old)) > 0) {
      n++;
    }
  } while (!rc && n > n_before);
  int report_rc = ccoup_append_differences(&report, &old);
  if (report.len) {
    fputs(report.data, stdout);
  }
  rc = rc ? rc : report_rc;
  fprintf(stderr, "promoted %zu of %zu unmanaged declarations\n", n, n + n_all);
  struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
  if (!rc) {
    rc = ccoup_load_graph(&g, 0);
  }
  struct ccoup_blocker *blockers = rc ? NULL : calloc(g.n + 1, sizeof *blockers);
  if (!rc) {
    rc = blockers ? ccoup_find_blockers(&g, &refused, blockers) : -ENOMEM;
  }
  if (!rc) {
    rc = ccoup_print_causes(&g, blockers);
  }
  ccoup_free_blockers(blockers, g.n);
  ccoup_free_graph(&g);
  ccoup_free_change_list(&old);
  ccoup_free_change_list(&refused);
  free(report.data);
  return rc ? 1 : 0;
}
