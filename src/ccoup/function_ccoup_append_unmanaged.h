// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_block.h"
#include "function_ccoup_add_file.h"
#include "function_ccoup_append_lines.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_is_view_target.h"
#include "function_ccoup_read_file.h"
/* Add an unmanaged declaration to a view, or a note about a file with errors. */
static int ccoup_append_unmanaged(struct ccoup_view *v, const struct ccoup_node *x) {
  const char *shown = x->path + strlen("src/unmanaged/");
  char marker[3 * PATH_MAX];
  struct ccoup_buf text = {0}, lines = {0};
  if (!x->name) {
    return ccoup_buf_printf(&v->text, "\n// ccoup unparsed %s\n", shown);
  }
  snprintf(marker, sizeof marker, "unmanaged %s %s:%d-%s:%d", x->type, shown, x->first, shown, x->last);
  int rc = ccoup_read_file(&text, ccoup_root_fd, x->path);
  if (!rc) {
    rc = ccoup_append_lines(&lines, &text, x->first, x->last);
  }
  if (!rc) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s\n%s", marker, lines.data);
  }
  if (!rc) {
    rc = ccoup_add_block(v, &(struct ccoup_view_block){
                              .marker = marker,
                              .text = lines.data,
                              .path = x->path,
                              .first = x->first,
                              .last = x->last,
                              .is_target = ccoup_is_view_target(v, x->name),
                            });
  }
  if (!rc) {
    rc = ccoup_add_file(v, x->path);
  }
  free(text.data);
  free(lines.data);
  return rc;
}
