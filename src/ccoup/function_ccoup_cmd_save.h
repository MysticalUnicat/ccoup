// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_find_mount.h"
#include "function_ccoup_read_fd.h"
#include "function_ccoup_read_query_hash.h"
#include "function_ccoup_read_view_id.h"
#include "function_ccoup_refuse_unmounted.h"
#include "function_ccoup_save_mounted.h"
#include "function_ccoup_save_unmounted.h"
/* Save a view from a file, or from standard input if file is NULL, and print the files
 * that are different then, and the errors in the code. If the project is mounted, the view
 * is saved there. */
static int ccoup_cmd_save(const char *project, const char *file) {
  char id[9], query[NAME_MAX + 1], hash[9] = "", mount[PATH_MAX];
  struct ccoup_settings settings;
  struct ccoup_buf text = {0}, wrong = {0};
  int fd = file ? open(file, O_RDONLY) : STDIN_FILENO;
  int rc = fd < 0 ? -errno : ccoup_buf_str(&text, "");
  if (!rc) {
    rc = ccoup_read_fd(&text, fd);
  }
  if (rc) {
    fprintf(stderr, "%s: %s\n", file ? file : "standard input", strerror(-rc));
    rc = 2;
  } else if (!ccoup_read_view_id(&text, id, query, &settings, &wrong)) {
    fprintf(stderr, "the first line is not that of a view, \"// ccoup view <id>: <query>\"\n");
    rc = 1;
  } else {
    int is_unmounted = ccoup_read_query_hash(&text, hash);
    int is_mounted = ccoup_find_mount(mount, sizeof mount, project);
    /* A mount knows the settings of its own views; for others, the first line is all there is. */
    if ((!is_mounted || is_unmounted) && wrong.len) {
      fputs(wrong.data, stderr);
      rc = 1;
    } else {
      rc = !is_mounted    ? ccoup_save_unmounted(&text, id, query, &settings, hash)
           : is_unmounted ? ccoup_refuse_unmounted(mount, query, &settings, hash)
                          : ccoup_save_mounted(mount, &text, id);
    }
  }
  if (file && fd >= 0) {
    close(fd);
  }
  free(text.data);
  free(wrong.data);
  return rc;
}
