// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/enum_ccoup_checks.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_find_errors.h"
#include "function_ccoup_set_checks.h"
/* Before unmanaged code is changed, find out which errors its files do not have yet.
 * Others cannot be told from those that a save makes: what Ccoup cannot parse, or a file
 * that is only meant to be included somewhere, can make correct code look wrong. */
static void ccoup_note_checks(struct ccoup_view *v, const struct ccoup_edit *edits, size_t n) {
  for (size_t i = 0; i < n; i++) {
    const struct ccoup_view_block *b = edits[i].old;
    if (b->checks != CCOUP_CHECK_UNKNOWN) {
      continue; /* the errors it has are from an earlier save */
    }
    struct ccoup_buf errors = {0};
    enum ccoup_checks checks = CCOUP_CHECK_NOTHING;
    if (ccoup_find_errors(&errors, b->path, 0) == 0 && !errors.len) {
      checks = ccoup_find_errors(&errors, b->path, 1) == 0 && !errors.len ? CCOUP_CHECK_NAMES : CCOUP_CHECK_SYNTAX;
    }
    ccoup_set_checks(v, b->path, checks);
    free(errors.data);
  }
}
