// ccoup
#include "ccoup/function_ccoup_cached_decls.h"
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <time.h>
#include "ccoup/function_ccoup_parse_file.h"
#include "ccoup/global_ccoup_decl_cache.h"
#include "ccoup/global_ccoup_decl_cache_lock.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_parse_options.h"
#include "ccoup/typedef_ccoup_parsed_decl_fn.h"
#include "function_ccoup_add_decl.h"
#include "function_ccoup_add_dep.h"
#include "function_ccoup_cache_entry.h"
#include "function_ccoup_clear.h"
#include "function_ccoup_is_current.h"
#include "function_ccoup_load_entry.h"
#include "function_ccoup_store_entry.h"
int ccoup_cached_decls(const char *project, const char *file, ccoup_parsed_decl_fn *fn, void *arg) {
  int rc;
  pthread_mutex_lock(&ccoup_decl_cache_lock);
  struct ccoup_entry *e = ccoup_cache_entry(&ccoup_decl_cache, file);
  if (!e) {
    pthread_mutex_unlock(&ccoup_decl_cache_lock);
    return -ENOMEM;
  }
  if (!e->n_deps) {
    ccoup_load_entry(e, "decls", project);
  }
  if (!ccoup_is_current(e)) {
    ccoup_clear(e);
    clock_gettime(CLOCK_REALTIME, &e->parsed);
    struct ccoup_parse_options options = {
      .decl = ccoup_add_decl,
      .dep = ccoup_add_dep,
      .arg = e,
      .quiet = 1,
      .defines = ccoup_project_defines,
      .n_defines = ccoup_n_project_defines,
    };
    e->result = ccoup_parse_file(project, file, &options);
    if (!e->out_of_memory) {
      ccoup_store_entry(e, "decls", project);
    }
  }
  rc = e->result;
  if (e->out_of_memory) {
    ccoup_clear(e);
    rc = -ENOMEM;
  }
  for (size_t i = 0; i < e->n_decls; i++) {
    fn(arg, &e->decls[i]);
  }
  pthread_mutex_unlock(&ccoup_decl_cache_lock);
  return rc;
}
