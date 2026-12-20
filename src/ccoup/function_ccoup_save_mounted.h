// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_print_current.h"
#include "function_ccoup_read_mounted.h"
#include "function_ccoup_write_mounted.h"
/* Save a view of a mount there, and print what that did. The mount finds the view by its
 * id, so any path does. */
static int ccoup_save_mounted(const char *mount, const struct ccoup_buf *text, const char *id) {
  char path[PATH_MAX];
  struct ccoup_buf out = {0}, yours = {0}, reason = {0};
  int n = snprintf(path, sizeof path, "%s/query/prefix/_.c", mount);
  int fd = n < (int)sizeof path ? open(path, O_WRONLY | O_TRUNC) : -1;
  if (fd < 0) {
    fprintf(stderr, "%s: %s\n", mount, strerror(n < (int)sizeof path ? errno : ENAMETOOLONG));
    return 1;
  }
  int rc = ccoup_write_mounted(fd, text);
  if (!rc) {
    snprintf(path, sizeof path, "/query/saved/%s/report", id);
    int read_rc = ccoup_read_mounted(&out, mount, path);
    if (read_rc) {
      fprintf(stderr, "saved, but there is no report: %s\n", strerror(-read_rc));
    } else {
      fwrite(out.data, 1, out.len, stdout);
    }
  } else {
    /* If this is not about the same text, it is from an earlier save. */
    snprintf(path, sizeof path, "/query/failed/%s/yours.c", id);
    int is_told = ccoup_read_mounted(&yours, mount, path) == 0 && strcmp(yours.data, text->data) == 0;
    snprintf(path, sizeof path, "/query/failed/%s/reason", id);
    is_told = is_told && ccoup_read_mounted(&reason, mount, path) == 0 && reason.len;
    fprintf(stderr, "%s%s", is_told ? reason.data : strerror(-rc), is_told ? "" : "\n");
    snprintf(path, sizeof path, "/query/failed/%s/current.c", id);
    if (is_told && rc == -ESTALE && ccoup_read_mounted(&out, mount, path) == 0) {
      ccoup_print_current(&out);
    }
  }
  free(out.data);
  free(yours.data);
  free(reason.data);
  return rc != 0;
}
