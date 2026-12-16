// ccoup
#pragma once
#include <pthread.h>
#include <stddef.h>
#include <time.h>
#include "ccoup/function_ccoup_cached_decls.h"
#include "ccoup/global_ccoup_is_filling.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_cached_uses.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_ignore_decl.h"
#include "function_ccoup_list_managed.h"
#include "function_ccoup_list_unmanaged.h"
#include "function_ccoup_seconds.h"
/* Parse all files of the project, so that the cache has everything. This is a thread
 * next to a mount; queries can come in between any two files. */
static void *ccoup_fill_cache(void *arg) {
  char **files = NULL;
  size_t n = 0, cap = 0, n_unmanaged;
  struct ccoup_include_list names = {.project = ccoup_project_path};
  struct timespec since = {0}, now;
  ccoup_list_unmanaged("src/unmanaged", &files, &n, &cap);
  n_unmanaged = n;
  ccoup_list_managed(&files, &n, &cap);
  for (size_t i = 0; i < n_unmanaged + n; i++) {
    pthread_mutex_lock(&ccoup_query_lock);
    if (!ccoup_is_filling) {
      pthread_mutex_unlock(&ccoup_query_lock);
      break;
    }
    clock_gettime(CLOCK_REALTIME, &now);
    if (ccoup_seconds(since, now) > 1) { /* files may have changed */
      ccoup_free_include_list(&names);
      names = (struct ccoup_include_list){.project = ccoup_project_path};
      since = now;
    }
    if (i < n_unmanaged) {
      ccoup_cached_decls(ccoup_project_path, files[i], ccoup_ignore_decl, NULL);
    } else {
      ccoup_cached_uses(&names, files[i - n_unmanaged]);
    }
    pthread_mutex_unlock(&ccoup_query_lock);
    nanosleep(&(struct timespec){0, 1000000}, NULL); /* let those waiting go first */
  }
  ccoup_free_include_list(&names);
  ccoup_free_strings(files, n);
  return arg;
}
