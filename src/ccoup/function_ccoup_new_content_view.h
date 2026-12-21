// ccoup
#pragma once
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_new_view.h"
#include "function_ccoup_print_settings.h"
#include "function_ccoup_query_hash.h"
#include "function_ccoup_text_hash.h"
/* Make a view as it is printed without a mount. Its id comes from its content, so that
 * ccoup_cmd_save() can tell whether making it again gives the same. */
static struct ccoup_view *ccoup_new_content_view(const char *query, const struct ccoup_settings *settings, int *rc) {
  struct ccoup_view *v = ccoup_new_view(query, settings, "00000000", rc);
  if (!v) {
    return NULL;
  }
  /* This has the query with its settings, the markers, the code and the unparsed files.
   * Errors are only shown by the process that saved the code, so not here. */
  size_t start = strcspn(v->text.data, "\n");
  struct ccoup_buf content = {0}, all = {0}, shown = {0};
  *rc = ccoup_buf_str(&shown, "");
  if (!*rc) {
    *rc = ccoup_print_settings(&shown, &v->settings, "; ", "");
  }
  if (!*rc) {
    *rc = ccoup_buf_printf(&content, "%s%s\n", query, shown.data);
  }
  for (size_t i = 0; !*rc && i < ccoup_n_project_defines; i++) {
    *rc = ccoup_buf_printf(&content, "-D%s\n", ccoup_project_defines[i]);
  }
  for (size_t i = 0; !*rc && i < v->n_files; i++) {
    *rc = ccoup_buf_printf(&content, "%016" PRIx64 " %s\n", v->files[i].state, v->files[i].path);
  }
  if (!*rc) {
    *rc = ccoup_buf_add(&content, v->text.data + start, v->text.len - start);
  }
  if (!*rc) {
    char hash[9];
    ccoup_query_hash(hash, query);
    snprintf(v->id, sizeof v->id, "%08x", (unsigned)(uint32_t)ccoup_text_hash(content.data, content.len));
    *rc = ccoup_buf_printf(&all, "// ccoup view %s: %s%s (%zu declarations), not mounted %s", v->id, query, shown.data,
                           v->n_blocks, hash);
  }
  if (!*rc) {
    *rc = ccoup_buf_add(&all, v->text.data + start, v->text.len - start);
  }
  free(content.data);
  free(shown.data);
  free(v->text.data);
  v->text = all;
  if (*rc) {
    ccoup_free_view(v);
    return NULL;
  }
  return v;
}
