// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_new_view_id.h"
/* Keep text that could not be saved, for /query/failed. query and settings are those of its
 * first line, for a view that is not kept. */
static void ccoup_refuse_save(const char *id, const char *query, const struct ccoup_settings *settings,
                              const struct ccoup_buf *text, const char *reason) {
  struct ccoup_view *v = *id ? ccoup_find_view(id) : NULL;
  if (!v) {
    if (!(v = calloc(1, sizeof *v))) {
      return;
    }
    if (*id) {
      snprintf(v->id, sizeof v->id, "%s", id);
    } else {
      ccoup_new_view_id(v->id);
    }
    v->query = strdup(query);
    v->settings = *settings;
  }
  free(v->failed);
  free(v->reason);
  v->failed = strdup(text->data);
  v->reason = strdup(reason);
  if (v->query && v->failed && v->reason) {
    ccoup_keep_view(v);
    return;
  }
  free(v->failed);
  free(v->reason);
  v->failed = v->reason = NULL;
}
