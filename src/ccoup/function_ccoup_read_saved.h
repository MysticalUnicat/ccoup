// ccoup
#pragma once
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_find_view.h"
/* Get the text of a file in /query/saved: name is "<id>/report". */
static int ccoup_read_saved(const char *name, struct ccoup_buf *out) {
  char id[9];
  const char *slash = strchr(name, '/');
  snprintf(id, sizeof id, "%.*s", (int)(slash - name), name);
  int rc = -ENOENT;
  pthread_mutex_lock(&ccoup_query_lock);
  struct ccoup_view *v = slash - name == 8 ? ccoup_find_view(id) : NULL;
  if (v && v->report && strcmp(slash + 1, "report") == 0) {
    rc = ccoup_buf_str(out, v->report);
  }
  pthread_mutex_unlock(&ccoup_query_lock);
  return rc;
}
