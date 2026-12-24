// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_checkable_id.h"
#include "function_ccoup_is_own_request.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_open_real.h"
#include "function_ccoup_open_view.h"
#include "function_ccoup_read_errors.h"
#include "function_ccoup_read_failed.h"
#include "function_ccoup_read_saved.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_open(const char *path, struct fuse_file_info *fi) {
  char name[PATH_MAX];
  struct ccoup_settings settings;
  enum ccoup_vkind kind = ccoup_virtual_kind(path, name, sizeof name, &settings);
  if (kind == CCOUP_V_NONE && !ccoup_is_virtual(path)) {
    return ccoup_open_real(openat(ccoup_root_fd, ccoup_rel(path), fi->flags & ~O_CREAT), fi);
  }
  if (kind == CCOUP_V_PROJECT) {
    return -ELOOP;
  }
  if (kind != CCOUP_V_VIEW && kind != CCOUP_V_FAILED_FILE && kind != CCOUP_V_SAVED_FILE && kind != CCOUP_V_CHECK_FILE &&
      kind != CCOUP_V_CHECKED_FILE && kind != CCOUP_V_ERRORS_FILE) {
    return kind == CCOUP_V_NONE ? -ENOENT : -EISDIR;
  }
  if (ccoup_is_own_request()) {
    return -EDEADLK;
  }
  char check[9] = "";
  if (kind == CCOUP_V_CHECK_FILE && !ccoup_checkable_id(check, name)) {
    return -ENOENT;
  }
  int is_writable = (fi->flags & O_ACCMODE) != O_RDONLY;
  if (is_writable && kind != CCOUP_V_VIEW && kind != CCOUP_V_CHECK_FILE) {
    return -EROFS;
  }
  struct ccoup_view_handle *h = calloc(1, sizeof *h);
  if (!h) {
    return -ENOMEM;
  }
  h->fd = -1;
  h->is_writable = is_writable;
  memcpy(h->check, check, sizeof check);
  /* What is written to check a view starts empty, and reading it gives nothing. */
  int rc = kind == CCOUP_V_FAILED_FILE            ? ccoup_read_failed(name, &h->b, 1)
           : kind == CCOUP_V_SAVED_FILE           ? ccoup_read_saved(name, &h->b, 0)
           : kind == CCOUP_V_CHECKED_FILE         ? ccoup_read_saved(name, &h->b, 1)
           : kind == CCOUP_V_ERRORS_FILE          ? ccoup_read_errors(name, &h->b)
           : kind == CCOUP_V_CHECK_FILE           ? 0
           : is_writable && (fi->flags & O_TRUNC) ? 0
                                                  : ccoup_open_view(name, &settings, &h->b);
  if (rc) {
    free(h->b.data);
    free(h);
    return rc;
  }
  fi->fh = (uint64_t)(uintptr_t)h;
  fi->direct_io = 1;
  return 0;
}
