// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_lacks_header.h"
#include "function_ccoup_note_unknown.h"
#include "function_ccoup_planned_text.h"
/* Find the errors in a file with this text, and with the planned files. Returns 1 if it cannot be parsed, and
 * c->messages says why. */
static int ccoup_check_code(struct ccoup_check *c, const char *path, const char *text) {
  struct ccoup_parse_options options = {
    .ref = ccoup_note_unknown,
    .file_text = ccoup_planned_text,
    .arg = c,
    .errors = &c->messages,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
    .text = text,
  };
  c->names.len = c->messages.len = 0;
  int rc = ccoup_parse_file(ccoup_project_path, path, &options);
  if (rc == 1 && !ccoup_lacks_header(&c->messages)) {
    /* It may only be about types, which are not checked in managed files either. */
    c->messages.len = 0;
    options.ref = NULL;
    rc = ccoup_parse_file(ccoup_project_path, path, &options);
  }
  return rc;
}
