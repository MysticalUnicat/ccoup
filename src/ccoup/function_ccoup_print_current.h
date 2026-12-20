// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_read_view_id.h"
#include "function_ccoup_view_path.h"
/* Print the text of a view instead of saving an old one, and say which it is. A mount
 * makes one for any first line, also if that has no query that makes sense. */
static void ccoup_print_current(const struct ccoup_buf *text) {
  char id[9], query[NAME_MAX + 1], path[PATH_MAX];
  if (ccoup_read_view_id(text, id, query) && ccoup_view_path(path, query)) {
    fprintf(stderr, "printed the view \"%s\" as it is now\n", query);
    fwrite(text->data, 1, text->len, stdout);
  }
}
