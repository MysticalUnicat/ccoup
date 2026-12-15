// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_block.h"
#include "function_ccoup_add_file.h"
#include "function_ccoup_append_decl_text.h"
#include "function_ccoup_append_errors.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_is_view_target.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_visible_end.h"
/* Add a managed declaration to a view: "// ccoup <module> <type> <name>" and
 * its text. */
static int ccoup_append_decl(struct ccoup_view *v, const struct ccoup_node *x) {
  char marker[3 * NAME_MAX];
  struct ccoup_buf file = {0}, text = {0};

  snprintf(marker, sizeof marker, "%s %s %s", x->module, x->type, x->name);
  int rc = ccoup_read_file(&file, ccoup_root_fd, x->path);
  if (!rc) {
    rc = ccoup_buf_str(&text, "");
  }
  if (!rc) {
    rc = ccoup_append_decl_text(&text, file.data, file.len);
  }
  if (!rc && text.len && text.data[text.len - 1] != '\n') {
    rc = ccoup_buf_str(&text, "\n");
  }
  if (!rc) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s\n", marker);
  }
  if (!rc) {
    rc = ccoup_append_errors(&v->text, x->path);
  }
  if (!rc) {
    rc = ccoup_buf_str(&v->text, text.data);
  }
  if (!rc) {
    text.data[ccoup_visible_end(text.data, text.len)] = '\0';
    rc = ccoup_add_block(v, &(struct ccoup_view_block){
                              .marker = marker,
                              .text = text.data,
                              .type = x->type,
                              .name = x->name,
                              .path = x->path,
                              .is_target = ccoup_is_view_target(v, x->name),
                            });
  }
  if (!rc) {
    rc = ccoup_add_file(v, x->path);
  }
  free(file.data);
  free(text.data);
  return rc;
}
