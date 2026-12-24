// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_read_planned.h"
#include "function_ccoup_start_edit.h"
/* Plan to delete the files of a declaration, and remember them in its edit, as they are in
 * plan->base. */
static int ccoup_plan_removal(struct ccoup_edit *e, struct ccoup_change_list *plan) {
  struct ccoup_buf file = {0}, header = {0};
  ccoup_start_edit(e, plan->base);
  int rc = ccoup_read_planned(&file, plan->base, e->old->path);
  if (!rc) {
    rc = ccoup_change_set(plan, e->old->path, NULL);
  }
  if (!rc && e->old_header[0]) {
    rc = ccoup_read_planned(&header, plan->base, e->old_header);
  }
  if (!rc && e->old_header[0]) {
    rc = ccoup_change_set(plan, e->old_header, NULL);
  }
  e->removed = file.data;
  e->removed_header = header.data;
  return rc;
}
