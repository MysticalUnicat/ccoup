// ccoup
#pragma once
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_plan_promotion.h"
#include "function_ccoup_try_changes.h"
/* Plan to make an unmanaged declaration managed, and see if that breaks anything. If so,
 * says what. */
static int ccoup_try_promotion(const struct ccoup_node *x, const char *module, struct ccoup_change_list *plan,
                               struct ccoup_buf *why) {
  int rc = ccoup_plan_promotion(x, module, plan, why);
  return rc ? rc : ccoup_try_changes(plan, x->name, why);
}
