// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_checks.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_find_block.h"
#include "function_ccoup_find_errors.h"
#include "function_ccoup_set_checks.h"
/* Find the errors that edits of unmanaged code have made, now that they are saved and v is
 * up to date. errors gets those of each edit. The edits are sorted by file, then from the
 * last line to the first. */
static void ccoup_check_edits(struct ccoup_view *v, const struct ccoup_edit *edits, size_t n,
                              struct ccoup_buf *errors) {
  for (size_t i = 0, next; i < n; i = next) {
    /* Not edits[i].old: the blocks may have moved. */
    const struct ccoup_view_block *b = ccoup_find_block(v, edits[i].marker);
    const char *path = b->path;
    enum ccoup_checks checks = b->checks;
    struct ccoup_buf found = {0};
    if (checks >= CCOUP_CHECK_SYNTAX) {
      ccoup_find_errors(&found, path, 0);
    }
    int in_names = !found.len && checks == CCOUP_CHECK_NAMES;
    if (in_names) {
      ccoup_find_errors(&found, path, 1);
    }
    /* It may be there for the compiler, and nothing after it was parsed. */
    if (found.len && strstr(found.data, ": error in opening file ")) {
      found.len = 0;
    }
    for (next = i; next < n && strcmp(ccoup_find_block(v, edits[next].marker)->path, path) == 0; next++)
      ;
    for (const char *s = found.len ? found.data : "", *end; *s; s = end) {
      int line;
      end = s + strcspn(s, "\n");
      end += *end == '\n';
      if (sscanf(s, "line %d: ", &line) != 1) {
        continue; /* in a header */
      }
      size_t j = i;
      while (j + 1 < next && ccoup_find_block(v, edits[j].marker)->first > line) {
        j++;
      }
      b = ccoup_find_block(v, edits[j].marker);
      /* What is wrong with the syntax can show further down. */
      if (!in_names || (b->first <= line && line <= b->last)) {
        ccoup_buf_add(&errors[j], s, (size_t)(end - s));
      }
    }
    if (!found.len) {
      ccoup_set_checks(v, path, CCOUP_CHECK_UNKNOWN);
    }
    free(found.data);
  }
}
