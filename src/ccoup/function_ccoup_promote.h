// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_append_report.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_can_promote.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_plan_promotion.h"
#include "function_ccoup_try_changes.h"
/* Make an unmanaged declaration a managed one, and print the files that changed. */
static int ccoup_promote(struct ccoup_graph *g, const char *type, const char *name, const char *module) {
  struct ccoup_change_list plan = {0};
  struct ccoup_buf why = {0}, report = {0};
  const struct ccoup_node *x = NULL;
  for (size_t i = 0; i < g->n && !x; i++) {
    if (g->v[i].ns < 0 && g->v[i].name && !strcmp(g->v[i].name, name) && !strcmp(g->v[i].type, type) &&
        strcmp(type, "enumerator") != 0) {
      x = &g->v[i];
    }
  }
  int rc = x ? 0 : -EINVAL;
  if (!x) {
    ccoup_buf_printf(&why, "src/unmanaged/ does not define it");
  } else if (!ccoup_can_promote(g, x, &why)) {
    rc = g->rc ? g->rc : -EINVAL;
  }
  if (!rc) {
    rc = ccoup_plan_promotion(x, module, &plan, &why);
  }
  if (!rc) {
    rc = ccoup_try_changes(&plan, name, &why);
  }
  if (!rc) {
    rc = ccoup_buf_str(&report, "");
  }
  if (!rc) {
    rc = ccoup_append_report(&report, &plan);
  }
  if (!rc) {
    rc = ccoup_apply_changes(ccoup_root_fd, &plan);
  }
  if (!rc) {
    fputs(report.data, stdout);
  }
  if (rc) {
    fprintf(stderr, "cannot promote %s %s: %s%s", type, name, why.len ? why.data : strerror(-rc),
            why.len && why.data[why.len - 1] == '\n' ? "" : "\n");
  }
  free(why.data);
  free(report.data);
  ccoup_free_change_list(&plan);
  return rc ? 1 : 0;
}
