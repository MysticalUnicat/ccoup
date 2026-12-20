// ccoup
#pragma once
#include <stdlib.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_tidy_errors.h"
/* Find the syntax errors in the text of an unmanaged file. Those in the file itself, not in
 * a header, start with "line <n>: ". */
static void ccoup_syntax_errors(struct ccoup_buf *out, const char *path, const char *text) {
  struct ccoup_buf messages = {0};
  struct ccoup_parse_options options = {
    .errors = &messages,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
    .text = text,
  };
  if (ccoup_parse_file(ccoup_project_path, path, &options) == 1) {
    ccoup_tidy_errors(out, messages.data, path);
  }
  free(messages.data);
}
