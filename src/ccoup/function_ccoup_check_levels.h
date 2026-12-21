// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/global_ccoup_level_names.h"
#include "ccoup/global_ccoup_setting_keys.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_find_block.h"
/* Whether the new text of a view leaves what it does not show in full as it was: those blocks
 * may only be left out, and only the view gives levels. v is the view as it was read. */
static int ccoup_check_levels(const struct ccoup_view *v, const struct ccoup_view *new, struct ccoup_buf *reason) {
  int rc = 0;
  for (size_t i = 0; i < new->n_blocks; i++) {
    const struct ccoup_view_block *b = &new->blocks[i], *old = ccoup_find_block(v, b->marker);
    const char *level = ccoup_level_names[b->level];
    if (!old && b->level != CCOUP_FULL) {
      ccoup_buf_printf(reason, "%s is not in this view, so it cannot have level %s\n", b->marker, level);
    } else if (!old) {
      continue;
    } else if (old->level == CCOUP_FULL && b->level != CCOUP_FULL) {
      ccoup_buf_printf(reason, "%s is shown in full, so it cannot have level %s\n", b->marker, level);
    } else if (old->level == CCOUP_FULL) {
      continue;
    } else if (b->level != old->level || strcmp(b->text, old->shown) != 0) {
      ccoup_buf_printf(reason,
                       "%s has level %s in this view, so it cannot be changed, only left out; to change it, "
                       "or to rename what it uses, use a view with %s=full\n",
                       b->marker, ccoup_level_names[old->level], ccoup_setting_keys[old->key]);
    } else {
      continue;
    }
    rc = -EINVAL;
  }
  return rc;
}
