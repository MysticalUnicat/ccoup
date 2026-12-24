// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
/* Get the hash of the query from the first line of a view, if it was printed without a
 * mount. It is the last word of the line; any other can have been replaced to rename
 * something. */
static int ccoup_read_query_hash(const struct ccoup_buf *text, char hash[9]) {
  size_t end = strcspn(text->data, "\n"), start = end;
  while (start > 0 && strchr("0123456789abcdef", text->data[start - 1])) {
    start--;
  }
  if (end - start != 8 || start == 0 || text->data[start - 1] != ' ' || !memmem(text->data, start, " (", 2)) {
    return 0;
  }
  snprintf(hash, 9, "%s", text->data + start);
  return 1;
}
