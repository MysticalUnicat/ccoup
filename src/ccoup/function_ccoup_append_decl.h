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
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_block.h"
#include "function_ccoup_add_file.h"
#include "function_ccoup_append_decl_text.h"
#include "function_ccoup_append_errors.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_is_signature_parsed.h"
#include "function_ccoup_is_view_target.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_view_signature.h"
#include "function_ccoup_visible_end.h"
/* Add a managed declaration to a view: "// ccoup <module> <type> <name>" and
 * its text, at a level that key gave it. names is for parsing what has errors. */
static int ccoup_append_decl(struct ccoup_view *v, const struct ccoup_node *x, enum ccoup_level level, int key,
                             struct ccoup_include_list *names) {
  char marker[3 * NAME_MAX];
  struct ccoup_buf file = {0}, text = {0}, shown = {0};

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
  int found = 0;
  if (!rc && level != CCOUP_FULL) {
    rc = ccoup_buf_str(&shown, "");
  }
  if (!rc && level == CCOUP_SIGNATURE) {
    found = ccoup_view_signature(&shown, x->type, x->name, text.data);
    rc = found < 0 ? found : 0;
  }
  if (found > 0 && (!strcmp(x->type, "function") || !strcmp(x->type, "global"))) {
    /* Errors before the body or value leave no signature to show. */
    const struct ccoup_entry *e = ccoup_cached_uses(names, x->path);
    found = !e || !e->result || ccoup_is_signature_parsed(names, x->path, shown.data);
  }
  if (!rc && level == CCOUP_SIGNATURE && !found) {
    shown.len = 0;
    rc = ccoup_buf_add(&shown, text.data, ccoup_visible_end(text.data, text.len));
  }
  if (!rc && level == CCOUP_FULL) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s\n", marker);
  } else if (!rc) {
    rc = ccoup_buf_printf(&v->text, "\n// ccoup %s %s\n", marker, ccoup_level_names[level]);
  }
  if (!rc && level == CCOUP_FULL) {
    rc = ccoup_append_errors(&v->text, x->path);
  }
  if (!rc) {
    rc = ccoup_buf_str(&v->text, level == CCOUP_FULL ? text.data : shown.data);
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
                              .level = level,
                              .key = key,
                              .shown = shown.data,
                            });
  }
  if (!rc) {
    rc = ccoup_add_file(v, x->path);
  }
  free(file.data);
  free(text.data);
  free(shown.data);
  return rc;
}
