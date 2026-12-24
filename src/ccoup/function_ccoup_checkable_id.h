// ccoup
#pragma once
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_find_view.h"
/* Get the id from the name of a file in /query/check, "<id>.c". Returns 0 if that is not of a
 * view that is remembered with its text, so one that cannot be checked. */
static int ccoup_checkable_id(char id[9], const char *name) {
  if (strlen(name) != 10 || strspn(name, "0123456789abcdef") != 8 || strcmp(name + 8, ".c") != 0) {
    return 0;
  }
  snprintf(id, 9, "%.8s", name);
  pthread_mutex_lock(&ccoup_query_lock);
  const struct ccoup_view *v = ccoup_find_view(id);
  int found = v && v->text.len;
  pthread_mutex_unlock(&ccoup_query_lock);
  return found;
}
