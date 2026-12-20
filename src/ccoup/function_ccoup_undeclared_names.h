// ccoup
#pragma once
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_add_unknown_line.h"
/* Find names in the text of an unmanaged file that nothing declares. Returns 1 if there
 * are any errors, of which those about types are not told, as for managed files. */
static int ccoup_undeclared_names(struct ccoup_buf *out, const char *path, const char *text) {
  struct ccoup_parse_options options = {
    .ref = ccoup_add_unknown_line,
    .arg = out,
    .quiet = 1,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
    .text = text,
  };
  return ccoup_parse_file(ccoup_project_path, path, &options);
}
