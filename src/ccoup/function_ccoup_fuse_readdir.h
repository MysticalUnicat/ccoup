// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_failed_names.h"
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/global_ccoup_query_types.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/global_ccoup_views.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_list_module_views.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_readdir(const char *path, void *dbuf, fuse_fill_dir_t fill, off_t off, struct fuse_file_info *fi,
                              enum fuse_readdir_flags flags) {
  (void)off;
  (void)fi;
  (void)flags;
  char name[PATH_MAX];
  enum ccoup_vkind kind = ccoup_virtual_kind(path, name, sizeof name, NULL);
  if (kind == CCOUP_V_VIEW || kind == CCOUP_V_FAILED_FILE || kind == CCOUP_V_SAVED_FILE || kind == CCOUP_V_PROJECT ||
      kind == CCOUP_V_CHECK_FILE || kind == CCOUP_V_CHECKED_FILE || kind == CCOUP_V_ERRORS_FILE) {
    return -ENOTDIR;
  }
  if (kind == CCOUP_V_NONE && ccoup_is_virtual(path)) {
    return -ENOENT;
  }
  char **extra = NULL;
  size_t n = 0, cap = 0;
  if (kind != CCOUP_V_NONE) {
    fill(dbuf, ".", NULL, 0, 0);
    fill(dbuf, "..", NULL, 0, 0);
    /* Any name works in these, so those are not listed; nor are settings, nor what is
     * in /query/check and /query/errors. */
    if (kind == CCOUP_V_QUERY || kind == CCOUP_V_SETTINGS) {
      if (kind == CCOUP_V_QUERY) {
        fill(dbuf, "check", NULL, 0, 0);
        fill(dbuf, "checked", NULL, 0, 0);
      }
      for (const char *const *t = ccoup_query_types; *t; t++) {
        fill(dbuf, *t, NULL, 0, 0);
      }
      if (kind == CCOUP_V_QUERY) {
        fill(dbuf, "errors", NULL, 0, 0);
        fill(dbuf, "failed", NULL, 0, 0);
      }
      fill(dbuf, "module", NULL, 0, 0);
      if (kind == CCOUP_V_QUERY) {
        fill(dbuf, "saved", NULL, 0, 0);
      }
      fill(dbuf, "src.c", NULL, 0, 0);
    }
    if (kind == CCOUP_V_MODULES) {
      ccoup_list_module_views(&extra, &n, &cap);
      for (size_t i = 0; i < n; i++) {
        fill(dbuf, extra[i], NULL, 0, 0);
      }
      ccoup_free_strings(extra, n);
    }
    pthread_mutex_lock(&ccoup_query_lock);
    int is_list = kind == CCOUP_V_FAILED || kind == CCOUP_V_SAVED || kind == CCOUP_V_CHECKED;
    for (struct ccoup_view *v = ccoup_views; is_list && v; v = v->next) {
      if (kind == CCOUP_V_FAILED ? v->failed != NULL : kind == CCOUP_V_SAVED ? v->report != NULL : v->checked != NULL) {
        fill(dbuf, v->id, NULL, 0, 0);
      }
    }
    int is_one = kind == CCOUP_V_FAILED_VIEW || kind == CCOUP_V_SAVED_VIEW || kind == CCOUP_V_CHECKED_VIEW;
    struct ccoup_view *v = is_one ? ccoup_find_view(name) : NULL;
    if (v && (kind == CCOUP_V_SAVED_VIEW ? v->report != NULL : kind == CCOUP_V_CHECKED_VIEW && v->checked != NULL)) {
      fill(dbuf, "report", NULL, 0, 0);
    }
    for (int i = 0; kind == CCOUP_V_FAILED_VIEW && v && v->failed && ccoup_failed_names[i]; i++) {
      fill(dbuf, ccoup_failed_names[i], NULL, 0, 0);
    }
    pthread_mutex_unlock(&ccoup_query_lock);
    return 0;
  }
  int fd = openat(ccoup_root_fd, ccoup_rel(path), O_RDONLY | O_DIRECTORY);
  if (fd < 0) {
    return -errno;
  }
  DIR *d = fdopendir(fd);
  if (!d) {
    close(fd);
    return -errno;
  }
  /* Views, and /query. */
  if (strcmp(path, "/") == 0) {
    ccoup_add_string(&extra, &n, &cap, "query");
    ccoup_add_string(&extra, &n, &cap, "src.c");
  } else if (strcmp(path, "/src") == 0) {
    ccoup_list_module_views(&extra, &n, &cap);
  }
  struct dirent *e;
  while ((e = readdir(d))) {
    if (strcmp(path, "/") == 0 && strncmp(e->d_name, ".ccoup-cache.db", 15) == 0) {
      continue;
    }
    for (size_t i = 0; i < n; i++) {
      if (strcmp(e->d_name, extra[i]) == 0) {
        extra[i][0] = '\0'; /* it is there already */
      }
    }
    fill(dbuf, e->d_name, NULL, 0, 0);
  }
  closedir(d);
  for (size_t i = 0; i < n; i++) {
    if (extra[i][0]) {
      fill(dbuf, extra[i], NULL, 0, 0);
    }
  }
  ccoup_free_strings(extra, n);
  return 0;
}
