// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_blank_lines.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_file_text.h"
#include "function_ccoup_find_block.h"
#include "function_ccoup_has_line.h"
#include "function_ccoup_syntax_errors.h"
#include "function_ccoup_undeclared_names.h"
/* Find the errors in unmanaged code that was changed, now that it is saved and v is up to
 * date. errors gets those of each edit. The edits are sorted by file, then from the last
 * line to the first. */
static void ccoup_check_edits(const struct ccoup_view *v, const struct ccoup_edit *edits, size_t n,
                              struct ccoup_buf *errors) {
  for (size_t i = 0, next; i < n; i = next) {
    /* Not edits[i].old: the blocks may have moved. */
    const char *path = ccoup_find_block(v, edits[i].marker)->path;
    for (next = i; next < n && strcmp(ccoup_find_block(v, edits[next].marker)->path, path) == 0; next++)
      ;
    char *text = NULL, *others = NULL; /* the file, and what it is without the changed code */
    struct ccoup_buf names = {0}, found = {0}, old = {0};
    if (ccoup_file_text(&text, path) == 0 && text && ccoup_undeclared_names(&names, path, text) == 1) {
      ccoup_syntax_errors(&found, path, text);
    }
    /* After a syntax error in a function, the parser knows no names. */
    int in_names = !found.len;
    if (in_names && names.len) {
      ccoup_buf_str(&found, names.data);
    }
    if (found.len && strstr(found.data, ": error in opening file ")) {
      found.len = 0; /* nothing after that was parsed, and the compiler may have the file */
    }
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
      const struct ccoup_view_block *b = ccoup_find_block(v, edits[j].marker);
      int is_told = b->first <= line && line <= b->last;
      if (!in_names && !is_told) {
        /* It can come from changed code further up, if it is not there without that. */
        if (!others && (others = strdup(text))) {
          for (size_t k = i; k < next; k++) {
            const struct ccoup_view_block *o = ccoup_find_block(v, edits[k].marker);
            ccoup_blank_lines(others, o->first, o->last);
          }
          ccoup_syntax_errors(&old, path, others);
        }
        is_told = others && !ccoup_has_line(&old, s);
      }
      if (is_told && !ccoup_has_line(&errors[j], s)) {
        ccoup_buf_add(&errors[j], s, (size_t)(end - s));
      }
    }
    free(text);
    free(others);
    free(names.data);
    free(found.data);
    free(old.data);
  }
}
