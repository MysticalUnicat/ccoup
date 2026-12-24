// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
/* Whether the parser stopped at an #include that it could not find. */
static int ccoup_lacks_header(const struct ccoup_buf *messages) {
  return messages->len && strstr(messages->data, ": error in opening file ");
}
