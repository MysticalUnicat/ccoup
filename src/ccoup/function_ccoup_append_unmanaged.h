// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_level_names.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_block.h"
#include "function_ccoup_add_file.h"
#include "function_ccoup_append_lines.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_is_view_target.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_view_signature.h"
#include "function_ccoup_visible_end.h"
/* Add an unmanaged declaration to a view, or a note about a file with errors. It is at a
 * level that key gave it; is_alone tells that its lines declare nothing else. */
static int ccoup_append_unmanaged(struct ccoup_view *v, const struct ccoup_node *x, enum ccoup_level level, int key,
                                  int is_alone) {
  const char *shown_path = x->path + strlen("src/unmanaged/");
  char marker[3 * PATH_MAX];
  struct ccoup_buf text = {0}, lines = {0}, shown = {0};
  if (!x->name) {
    return ccoup_buf_printf(&v->text, "\n// ccoup unparsed %s\n", shown_path);
  }
  snprintf(marker, sizeof marker, "unmanaged %s %s:%d-%s:%d", x->type, shown_path, x->first, shown_path, x->last);
  int rc = ccoup_read_file(&text, ccoup_root_fd, x->path);
  if (!rc) {
    rc = ccoup_append_lines(&lines, &text, x->first, x->last);
  }
  int found = 0;
  if (!rc && level != CCOUP_FULL) {
    rc = ccoup_buf_str(&shown, "");
  }
  if (!rc && level == CCOUP_SIGNATURE && is_alone) {
    found = ccoup_view_signature(&shown, x->type, x->name, lines.data);
    rc = found < 0 ? found : 0;
  }
  if (!rc && level == CCOUP_SIGNATURE && !found) {
    rc = ccoup_buf_add(&shown, lines.data, ccoup_visible_end(lines.data, lines.len));
  }
  if (!rc && level == CCOUP_FULL) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s\n%s", marker, lines.data);
  } else if (!rc) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s %s\n%s", marker, ccoup_level_names[level], shown.data);
  }
  if (!rc) {
    rc = ccoup_add_block(v, &(struct ccoup_view_block){
                              .marker = marker,
                              .text = lines.data,
                              .path = x->path,
                              .first = x->first,
                              .last = x->last,
                              .is_target = ccoup_is_view_target(v, x->name),
                              .level = level,
                              .key = key,
                              .shown = shown.data,
                            });
  }
  if (!rc) {
    rc = ccoup_add_file(v, x->path);
  }
  free(text.data);
  free(lines.data);
  free(shown.data);
  return rc;
}
