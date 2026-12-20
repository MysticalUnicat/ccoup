// ccoup
#pragma once
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_parsed_ref.h"
#include "function_ccoup_buf_printf.h"
/* Add a message if a use is of something that nothing declares. */
static void ccoup_note_unknown(void *arg, const struct ccoup_parsed_ref *r) {
  struct ccoup_check *c = arg;
  if (!r->path && !r->is_tag) { /* C does not mind unknown structs */
    ccoup_buf_printf(&c->names, "line %d: nothing declares %s\n", r->line, r->name);
  }
}
