// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_read_view_id.h"
#include "function_ccoup_save_edits.h"
/* Find out what saving the text of view id would do, and keep that in its checked. A save
 * that would be refused gives its reasons there, with "refused " before each line. Changes no
 * file, nor the view, and adds nothing to /query/failed. Fails with -EINVAL if the first line
 * is not that of the view. */
static int ccoup_check_view(const struct ccoup_buf *text, const char *id) {
  char got[9], query[NAME_MAX + 1];
  struct ccoup_settings settings;
  struct ccoup_buf reason = {0}, refused = {0};
  if (!ccoup_read_view_id(text, got, query, &settings, NULL) || strcmp(got, id) != 0) {
    return -EINVAL;
  }
  pthread_mutex_lock(&ccoup_query_lock);
  struct ccoup_view *v = ccoup_find_view(id);
  int rc = v && v->text.len ? ccoup_save_edits(v, text->data, text->len, 1, &reason) : -ESTALE;
  /* Being refused is an answer too, if there is a reason. */
  if (v && v->text.len && rc && reason.len) {
    rc = ccoup_buf_str(&refused, "");
    for (const char *s = reason.data; !rc && *s; s += *s == '\n') {
      size_t n = strcspn(s, "\n");
      rc = ccoup_buf_printf(&refused, "refused %.*s\n", (int)n, s);
      s += n;
    }
    if (!rc) {
      free(v->checked);
      v->checked = refused.data;
      refused.data = NULL;
    }
  }
  pthread_mutex_unlock(&ccoup_query_lock);
  free(reason.data);
  free(refused.data);
  return rc;
}
