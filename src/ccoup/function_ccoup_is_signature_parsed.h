// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_is_typedef_use.h"
#include "function_ccoup_names_text.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_set_module.h"
/* Whether a managed file that has errors can be parsed with its declaration replaced by
 * a signature of it, so that the errors are all in its body or value. */
static int ccoup_is_signature_parsed(struct ccoup_include_list *l, const char *path, const char *signature) {
  struct ccoup_buf file = {0}, text = {0}, stripped = {0};
  struct ccoup_entry e = {.names = l};
  int rc = ccoup_read_file(&file, ccoup_root_fd, path);
  if (!rc) {
    rc = ccoup_buf_str(&text, "");
  }
  if (!rc && file.len) {
    rc = ccoup_buf_add(&text, file.data, (size_t)(ccoup_code_start(file.data) - file.data));
  }
  if (!rc) {
    rc = ccoup_buf_str(&text, signature);
  }
  if (!rc) {
    ccoup_set_module(l, path);
    rc = ccoup_names_text(l, &stripped, &text);
  }
  if (!rc) {
    struct ccoup_parse_options options = {
      .is_typedef = ccoup_is_typedef_use,
      .arg = &e,
      .quiet = 1,
      .defines = ccoup_project_defines,
      .n_defines = ccoup_n_project_defines,
      .text = stripped.data,
    };
    rc = ccoup_parse_file(ccoup_project_path, path, &options);
  }
  free(file.data);
  free(text.data);
  free(stripped.data);
  return rc == 0;
}
