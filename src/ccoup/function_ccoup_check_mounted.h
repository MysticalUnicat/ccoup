// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_read_mounted.h"
#include "function_ccoup_write_mounted.h"
/* Check a view in a mount, and print what saving it would do. Returns the exit status: 0 if it
 * would be saved, 1 if refused, 2 if it cannot be checked. */
static int ccoup_check_mounted(const char *mount, const struct ccoup_buf *text, const char *id) {
  char path[PATH_MAX];
  struct ccoup_buf out = {0};
  /* Another check of the same view could replace the report before it is read. So others
   * that check wait here until this process ends. Editors do not. */
  if (flock(ccoup_root_fd, LOCK_EX) != 0) {
    perror("cannot lock the project");
    return 2;
  }
  int n = strlen(id) == 8 ? snprintf(path, sizeof path, "%s/query/check/%s.c", mount, id) : -1;
  int fd = n >= 0 && n < (int)sizeof path ? open(path, O_WRONLY | O_TRUNC) : -1;
  if (fd < 0 && (n < 0 || errno == ENOENT)) { /* as a save would be refused */
    printf("refused view %s was read too long ago, or before mounting\n", id);
    return 1;
  }
  if (fd < 0) {
    fprintf(stderr, "%s: %s\n", mount, strerror(n < (int)sizeof path ? errno : ENAMETOOLONG));
    return 2;
  }
  int rc = ccoup_write_mounted(fd, text);
  if (!rc) {
    snprintf(path, sizeof path, "/query/checked/%s/report", id);
    rc = ccoup_read_mounted(&out, mount, path);
  }
  if (rc) {
    fprintf(stderr, "%s: %s\n", mount, strerror(-rc));
    free(out.data);
    return 2;
  }
  fwrite(out.data, 1, out.len, stdout);
  int is_refused = strncmp(out.data, "refused ", 8) == 0;
  free(out.data);
  return is_refused;
}
