// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_print_settings.h"
#include "function_ccoup_read_view_id.h"
#include "function_ccoup_view_path.h"
/* Print the text of a view instead of saving an old one, and say which it is. A mount
 * makes one for any first line, also if that has no query that makes sense. */
static void ccoup_print_current(const struct ccoup_buf *text) {
  char id[9], query[NAME_MAX + 1], path[PATH_MAX];
  struct ccoup_settings settings;
  struct ccoup_buf shown = {0};
  if (ccoup_read_view_id(text, id, query, &settings, NULL) && ccoup_view_path(path, query, &settings) &&
      !ccoup_buf_str(&shown, "") && !ccoup_print_settings(&shown, &settings, "; ", "")) {
    fprintf(stderr, "printed the view \"%s%s\" as it is now\n", query, shown.data);
    fwrite(text->data, 1, text->len, stdout);
  }
  free(shown.data);
}
