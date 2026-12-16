// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/global_ccoup_use_cache.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "function_ccoup_add_dep.h"
#include "function_ccoup_add_free_use.h"
#include "function_ccoup_add_include_uses.h"
#include "function_ccoup_add_ref_use.h"
#include "function_ccoup_cache_entry.h"
#include "function_ccoup_clear.h"
#include "function_ccoup_is_current.h"
#include "function_ccoup_is_typedef_use.h"
#include "function_ccoup_is_unmanaged_path.h"
#include "function_ccoup_load_entry.h"
#include "function_ccoup_names_text.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_set_module.h"
#include "function_ccoup_store_entry.h"
/* What a file uses, or NULL if out of memory. Managed files do not need to have
 * their #include lines, and their names are not looked up yet. */
static const struct ccoup_entry *ccoup_cached_uses(struct ccoup_include_list *l, const char *file) {
  struct ccoup_entry *e = ccoup_cache_entry(&ccoup_use_cache, file);
  int is_managed = !ccoup_is_unmanaged_path(file);
  if (e && !e->n_deps) {
    ccoup_load_entry(e, "uses", ccoup_project_path);
  }
  /* If it could not be parsed, some new typedef may have changed that. */
  if (!e || (ccoup_is_current(e) && !(is_managed && e->result))) {
    return e;
  }
  ccoup_clear(e);
  clock_gettime(CLOCK_REALTIME, &e->parsed);
  e->names = l;
  ccoup_set_module(l, file);
  struct ccoup_parse_options options = {
    .dep = ccoup_add_dep,
    .arg = e,
    .quiet = 1,
    .defines = ccoup_project_defines,
    .n_defines = ccoup_n_project_defines,
  };
  struct ccoup_buf text = {0}, stripped = {0};
  int rc = 0;
  if (is_managed) {
    options.free_name = ccoup_add_free_use;
    options.is_typedef = ccoup_is_typedef_use;
    rc = ccoup_read_file(&text, ccoup_root_fd, file);
    if (!rc) {
      rc = ccoup_names_text(l, &stripped, &text);
    }
    options.text = stripped.data;
  } else {
    options.ref = ccoup_add_ref_use;
  }
  e->result = rc ? rc : ccoup_parse_file(ccoup_project_path, file, &options);
  if (is_managed && e->result && text.len) {
    ccoup_add_include_uses(e, &text);
  }
  free(text.data);
  free(stripped.data);
  if (!e->out_of_memory) {
    ccoup_store_entry(e, "uses", ccoup_project_path);
    return e;
  }
  ccoup_clear(e);
  return NULL;
}
