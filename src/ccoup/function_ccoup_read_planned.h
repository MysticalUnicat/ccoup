// ccoup
#pragma once
#include <errno.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_lookup.h"
#include "function_ccoup_read_file.h"
/* Append the text of a project file as a plan has it, or what that is on top of, or else as
 * it is now. plan can be NULL. */
static int ccoup_read_planned(struct ccoup_buf *b, const struct ccoup_change_list *plan, const char *path) {
  const struct ccoup_change *c = ccoup_change_lookup(plan, path);
  if (!c) {
    return ccoup_read_file(b, ccoup_root_fd, path);
  }
  return c->text ? ccoup_buf_str(b, c->text) : -ENOENT;
}
