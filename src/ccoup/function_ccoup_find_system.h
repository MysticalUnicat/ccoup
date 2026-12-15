// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/global_ccoup_system_headers.h"
#include "ccoup/struct_ccoup_system_header.h"
#include "function_ccoup_has_word.h"
/* The system header to include for a name, or NULL. */
static const char *ccoup_find_system(const char *name, int ccoup_is_typedef) {
  for (const struct ccoup_system_header *h = ccoup_system_headers; h->path; h++) {
    if (ccoup_has_word(ccoup_is_typedef ? h->typedefs : h->names, name)) {
      return h->path;
    }
  }
  return NULL;
}
