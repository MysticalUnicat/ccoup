// ccoup
#pragma once
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_ccoup_level.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_add_block.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_visible_end.h"
/* Add a block that has been read to a view, unless it is empty and has no level. */
static int ccoup_end_block(struct ccoup_view *v, const char *marker, enum ccoup_level level, struct ccoup_buf *text,
                           struct ccoup_buf *reason) {
  const char *s = text->data;
  size_t end = text->len ? ccoup_visible_end(s, text->len) : 0, start = 0;
  for (size_t i = 0; i < end && isspace((unsigned char)s[i]); i++) {
    if (s[i] == '\n') {
      start = i + 1;
    }
  }
  int rc = 0;
  if (start < end || (marker && level != CCOUP_FULL)) {
    if (start < end && (!marker || strncmp(marker, "unparsed ", 9) == 0)) {
      ccoup_buf_printf(reason, "there is code under no \"// ccoup <module> <type> <name>\" line\n");
      rc = -EINVAL;
    }
    for (size_t i = 0; !rc && i < v->n_blocks; i++) {
      if (strcmp(v->blocks[i].marker, marker) == 0) {
        ccoup_buf_printf(reason, "\"// ccoup %s\" is there twice\n", marker);
        rc = -EINVAL;
      }
    }
    if (start < end) {
      text->data[end] = '\0';
    }
    if (!rc) {
      rc = ccoup_add_block(v, &(struct ccoup_view_block){
                                .marker = (char *)marker,
                                .text = start < end ? text->data + start : "",
                                .level = level,
                              });
    }
  }
  text->len = 0;
  return rc;
}
