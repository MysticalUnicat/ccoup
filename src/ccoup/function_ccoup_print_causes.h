// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_blocker.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_cause.h"
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_cause_cmp.h"
#include "function_ccoup_find_cause.h"
#include "function_ccoup_grow.h"
/* Tell what blocks the declarations that cannot be promoted, a line for each cause. */
static int ccoup_print_causes(const struct ccoup_graph *g, struct ccoup_blocker *b) {
  struct ccoup_cause *v = NULL;
  size_t n = 0, cap = 0;
  int rc = 0;
  for (size_t i = 0; !rc && i < g->n; i++) {
    struct ccoup_buf text = {0};
    size_t n_blocked = 0;
    if (!b[i].is_blocked || b[i].is_told) {
      continue;
    }
    rc = ccoup_find_cause(g, b, i, &text, &n_blocked);
    if (!rc && text.len && !ccoup_grow((void **)&v, n, &cap, sizeof *v)) {
      rc = -ENOMEM;
    }
    if (!rc && text.len) {
      v[n] = (struct ccoup_cause){text.data, n_blocked, n};
      n++;
    } else {
      free(text.data);
    }
  }
  if (n) {
    qsort(v, n, sizeof *v, ccoup_cause_cmp);
  }
  for (size_t i = 0; i < n; i++) {
    if (!rc && v[i].n_blocked) {
      fprintf(stderr, "%s (blocks %zu)\n", v[i].text, v[i].n_blocked);
    } else if (!rc) {
      fprintf(stderr, "%s\n", v[i].text);
    }
    free(v[i].text);
  }
  free(v);
  return rc;
}
