// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_checkable_id.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_handle_of.h"
#include "function_ccoup_is_own_request.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_new_view.h"
#include "function_ccoup_read_errors.h"
#include "function_ccoup_read_failed.h"
#include "function_ccoup_read_saved.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_getattr(const char *path, struct stat *st, struct fuse_file_info *fi) {
  char name[PATH_MAX];
  struct ccoup_settings settings;
  const struct ccoup_view_handle *h = fi ? ccoup_handle_of(fi) : NULL;
  if (h && h->fd >= 0) {
    return fstat(h->fd, st) ? -errno : 0;
  }
  enum ccoup_vkind kind = ccoup_virtual_kind(path, name, sizeof name, &settings);
  if (kind == CCOUP_V_NONE) {
    if (ccoup_is_virtual(path)) {
      return -ENOENT;
    }
    return fstatat(ccoup_root_fd, ccoup_rel(path), st, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
  }
  memset(st, 0, sizeof *st);
  st->st_uid = getuid();
  st->st_gid = getgid();
  if (kind == CCOUP_V_CHECK_FILE) { /* can only be written */
    char id[9];
    if (ccoup_is_own_request()) {
      return -EDEADLK;
    }
    if (!ccoup_checkable_id(id, name)) {
      return -ENOENT;
    }
    st->st_nlink = 1;
    st->st_mode = S_IFREG | 0200;
    st->st_size = h && h->is_dirty ? (off_t)h->b.len : 0;
    return 0;
  }
  if (kind == CCOUP_V_ERRORS_FILE) {
    if (ccoup_is_own_request()) {
      return -EDEADLK;
    }
    struct ccoup_buf b = {0};
    int rc = h ? 0 : ccoup_read_errors(name, &b);
    st->st_nlink = 1;
    st->st_mode = S_IFREG | 0444;
    st->st_size = (off_t)(h ? h->b.len : b.len);
    free(b.data);
    return rc;
  }
  if (kind == CCOUP_V_VIEW || kind == CCOUP_V_FAILED_FILE || kind == CCOUP_V_SAVED_FILE ||
      kind == CCOUP_V_CHECKED_FILE) {
    if (ccoup_is_own_request()) {
      return -EDEADLK;
    }
    int rc = 0;
    struct ccoup_buf b = {0};
    st->st_nlink = 1;
    st->st_mode = S_IFREG | (kind == CCOUP_V_VIEW ? 0644 : 0444);
    if (kind != CCOUP_V_VIEW) {
      rc = kind == CCOUP_V_FAILED_FILE ? ccoup_read_failed(name, &b, 0)
                                       : ccoup_read_saved(name, &b, kind == CCOUP_V_CHECKED_FILE);
      st->st_size = (off_t)b.len;
      free(b.data);
    } else {
      pthread_mutex_lock(&ccoup_query_lock);
      struct ccoup_view *v = ccoup_new_view(name, &settings, "00000000", &rc);
      if (v) {
        st->st_size = (off_t)v->text.len;
        st->st_mtim = st->st_ctim = st->st_atim = v->mtime;
      }
      ccoup_free_view(v);
      pthread_mutex_unlock(&ccoup_query_lock);
    }
    if (h && h->is_dirty) {
      st->st_size = (off_t)h->b.len;
    }
    return rc;
  }
  if (kind == CCOUP_V_PROJECT) {
    st->st_mode = S_IFLNK | 0777;
    st->st_nlink = 1;
    return 0;
  }
  st->st_mode = S_IFDIR | 0555;
  st->st_nlink = 2;
  if (kind == CCOUP_V_FAILED_VIEW || kind == CCOUP_V_SAVED_VIEW || kind == CCOUP_V_CHECKED_VIEW) {
    if (ccoup_is_own_request()) {
      return -EDEADLK;
    }
    pthread_mutex_lock(&ccoup_query_lock);
    struct ccoup_view *v = ccoup_find_view(name);
    int found = v && (kind == CCOUP_V_FAILED_VIEW  ? v->failed != NULL
                      : kind == CCOUP_V_SAVED_VIEW ? v->report != NULL
                                                   : v->checked != NULL);
    pthread_mutex_unlock(&ccoup_query_lock);
    return found ? 0 : -ENOENT;
  }
  return 0;
}
