// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_add_unknown_line.h"
#include "function_ccoup_tidy_errors.h"
/* Find errors in an unmanaged file of the same kinds as ccoup_compose() does in managed
 * ones: in the syntax, or else names that nothing declares. Those in the file itself start
 * with "line <n>: ". */
static int ccoup_find_errors(struct ccoup_buf *errors, const char *path, int in_names) {
  struct ccoup_buf messages = {0};
  struct ccoup_parse_options options = {
    .ref = in_names ? ccoup_add_unknown_line : NULL,
    .arg = errors,
    .errors = &messages,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
  };
  int rc = ccoup_parse_file(ccoup_project_path, path, &options);
  if (rc == 1) { /* with in_names, these are about types, which are not checked in managed files */
    rc = in_names ? 0 : ccoup_tidy_errors(errors, messages.data, path);
  }
  free(messages.data);
  return rc;
}
