// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_project_id.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_readlink(const char *path, char *out, size_t size) {
  char rest[NAME_MAX + 1], id[64];
  if (ccoup_virtual_kind(path, rest, sizeof rest, NULL) == CCOUP_V_PROJECT && ccoup_project_id(id)) {
    snprintf(out, size, "%s", id);
    return 0;
  }
  if (ccoup_is_virtual(path)) {
    return -EINVAL;
  }
  ssize_t n = readlinkat(ccoup_root_fd, ccoup_rel(path), out, size - 1);
  if (n < 0) {
    return -errno;
  }
  out[n] = '\0';
  return 0;
}
