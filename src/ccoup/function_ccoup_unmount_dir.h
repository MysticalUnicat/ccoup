// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <linux/magic.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/vfs.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_find_mount.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_skip_dir.h"
/* If a directory was found through the mount of the project, where it has another identity,
 * find it in the project itself. Returns 1 if name in it is a view, or under /query. */
static int ccoup_unmount_dir(struct stat *st, const char *dir, const char *name) {
  char link[64], path[PATH_MAX], mount[PATH_MAX];
  struct statfs fs;
  int fd = open(dir, O_PATH | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0) {
    return 0;
  }
  snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
  ssize_t n = fstatfs(fd, &fs) == 0 && fs.f_type == FUSE_SUPER_MAGIC ? readlink(link, path, sizeof path - 1) : -1;
  close(fd);
  if (n < 0 || !ccoup_find_mount(mount, sizeof mount, "")) {
    return 0;
  }
  path[n] = '\0';
  struct stat real;
  const char *rest = strcmp(path, mount) == 0 ? "" : ccoup_skip_dir(path, mount);
  if (!rest) {
    return 0;
  }
  if (fstatat(ccoup_root_fd, *rest ? rest : ".", &real, 0) == 0) {
    *st = real;
  }
  char full[2 * PATH_MAX];
  snprintf(full, sizeof full, "%s%s/%s", *rest ? "/" : "", rest, name);
  return ccoup_is_virtual(full);
}
