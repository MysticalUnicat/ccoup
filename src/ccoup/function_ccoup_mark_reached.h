// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_blocker.h"
/* Mark a node and all that it waits for, directly or through others, or, with to_users, all
 * that waits for it. With only_waiting, none that has a reason of its own is passed. */
static int ccoup_mark_reached(const struct ccoup_blocker *b, size_t n, size_t start, int to_users, int only_waiting,
                              char *marks) {
  size_t *todo = malloc(n * sizeof *todo), n_todo = 0;
  if (!todo) {
    return -ENOMEM;
  }
  if (!marks[start]) {
    marks[start] = 1;
    todo[n_todo++] = start;
  }
  while (n_todo) {
    const struct ccoup_blocker *x = &b[todo[--n_todo]];
    const size_t *next = to_users ? x->users : x->waits;
    for (size_t i = 0; i < (to_users ? x->n_users : x->n_waits); i++) {
      if (!marks[next[i]] && !(only_waiting && b[next[i]].why)) {
        marks[next[i]] = 1;
        todo[n_todo++] = next[i];
      }
    }
  }
  free(todo);
  return 0;
}
