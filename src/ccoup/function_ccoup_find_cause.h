// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_blocker.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_mark_reached.h"
/* Describe what blocks node i, if that is a cause and not told yet: a reason of its own,
 * which can go for its whole file, or a circle that it is in. Else the text stays empty. */
static int ccoup_find_cause(const struct ccoup_graph *g, struct ccoup_blocker *b, size_t i, struct ccoup_buf *text,
                            size_t *n_blocked) {
  const struct ccoup_node *x = &g->v[i];
  size_t n_path = strlen(x->path), n_members = 0;
  int is_file = b[i].why && strncmp(b[i].why, x->path, n_path) == 0 && b[i].why[n_path] == ' ';
  char *blocked = calloc(g->n, 1), *members = calloc(g->n, 1);
  int rc = blocked && members ? 0 : -ENOMEM;
  if (!rc && !b[i].why) {
    rc = ccoup_mark_reached(b, g->n, i, 0, 1, members);
    if (!rc) {
      rc = ccoup_mark_reached(b, g->n, i, 1, 1, blocked);
    }
  }
  for (size_t j = i; !rc && j < g->n; j++) { /* those before are told */
    int is_member = !b[i].why ? blocked[j] && members[j]
                    : is_file ? b[j].why && !strcmp(g->v[j].path, x->path) && !strcmp(b[j].why, b[i].why)
                              : j == i;
    members[j] = (char)is_member;
    n_members += (size_t)is_member;
  }
  int is_cause = b[i].why || n_members > 1;
  if (!rc) {
    memset(blocked, 0, g->n);
  }
  for (size_t j = i, n = 0; !rc && is_cause && j < g->n; j++) {
    if (!members[j]) {
      continue;
    }
    b[j].is_told = 1;
    rc = ccoup_mark_reached(b, g->n, j, 1, 0, blocked);
    if (!rc && !is_file) {
      const struct ccoup_node *y = &g->v[j];
      rc = ccoup_buf_printf(text, "%s%s %s %s:%d", n++ ? ", " : "", y->type, y->name, y->path, y->first);
    }
  }
  if (!rc && is_cause) {
    rc = ccoup_buf_printf(text, "%s%s", is_file ? "" : ": ", b[i].why ? b[i].why : "they need each other");
  }
  *n_blocked = 0;
  for (size_t j = 0; !rc && j < g->n; j++) {
    *n_blocked += blocked[j] != 0;
  }
  /* Of a file, only what stands for all of it is not counted. */
  *n_blocked -= rc ? 0 : !is_file ? n_members : !x->name;
  free(blocked);
  free(members);
  return rc;
}
