// ccoup
#pragma once
#include <pthread.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_new_view.h"
#include "function_ccoup_new_view_id.h"
/* Make a view that can be saved, and copy its text. */
static int ccoup_open_view(const char *query, const struct ccoup_settings *settings, struct ccoup_buf *out) {
  int rc;
  char id[9];
  pthread_mutex_lock(&ccoup_query_lock);
  ccoup_new_view_id(id);
  struct ccoup_view *v = ccoup_new_view(query, settings, id, &rc);
  if (v) {
    rc = ccoup_buf_add(out, v->text.data, v->text.len);
    ccoup_keep_view(v);
  }
  pthread_mutex_unlock(&ccoup_query_lock);
  return rc;
}
