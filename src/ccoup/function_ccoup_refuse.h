// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_set.h"
/* Remember, on one line, why the trial run refused a declaration. */
static int ccoup_refuse(struct ccoup_change_list *refused, const struct ccoup_node *x, struct ccoup_buf *why) {
  struct ccoup_buf id = {0};
  while (why->len && why->data[why->len - 1] == '\n') {
    why->data[--why->len] = '\0';
  }
  for (size_t i = 0; i < why->len; i++) {
    why->data[i] = why->data[i] == '\n' ? ' ' : why->data[i];
  }
  int rc = ccoup_buf_printf(&id, "%s %s", x->type, x->name);
  if (!rc) {
    rc = ccoup_change_set(refused, id.data, why->len ? why->data : "it cannot be planned");
  }
  free(id.data);
  return rc;
}
