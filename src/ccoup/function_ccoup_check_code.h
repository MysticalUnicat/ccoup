// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_lacks_header.h"
#include "function_ccoup_note_unknown.h"
#include "function_ccoup_reach_header.h"
/* Find the errors in an unmanaged file as it will be. Returns 1 if it cannot be parsed, and
 * c->messages says why. */
static int ccoup_check_code(struct ccoup_check *c, const char *path) {
  char project[PATH_MAX];
  struct ccoup_parse_options options = {
    .ref = ccoup_note_unknown,
    .dep = ccoup_reach_header,
    .arg = c,
    .errors = &c->messages,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
  };
  if (snprintf(project, sizeof project, "%s%s", c->base, c->root) >= PATH_MAX) {
    return -ENAMETOOLONG;
  }
  c->names.len = c->messages.len = 0;
  int rc = ccoup_parse_file(project, path, &options);
  if (rc == 1 && !ccoup_lacks_header(&c->messages)) {
    /* It may only be about types, which are not checked in managed files either. */
    c->messages.len = 0;
    options.ref = NULL;
    rc = ccoup_parse_file(project, path, &options);
  }
  return c->rc ? c->rc : rc;
}
