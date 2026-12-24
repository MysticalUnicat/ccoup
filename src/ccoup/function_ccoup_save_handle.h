// ccoup
#pragma once
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_check_view.h"
#include "function_ccoup_save_view.h"
/* Save what was written to an open view, or check it. Nothing written means nothing to do:
 * closing happens more than once, and views are emptied before they are written. */
static int ccoup_save_handle(struct ccoup_view_handle *h) {
  if (h->is_dirty && h->b.len) {
    h->rc = h->check[0] ? ccoup_check_view(&h->b, h->check) : ccoup_save_view(&h->b, 0);
    h->is_dirty = 0;
  }
  return h->rc;
}
