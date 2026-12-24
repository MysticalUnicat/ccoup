// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "function_ccoup_find_query.h"
#include "function_ccoup_print_current.h"
#include "function_ccoup_print_refused.h"
#include "function_ccoup_read_mounted.h"
#include "function_ccoup_view_path.h"
/* Refuse a view that was printed without a mount, now that there is one, and print that
 * of the mount. Everyone who printed it has the same id, so the mount could not tell who
 * has seen what. A check only says that it would be refused. */
static int ccoup_refuse_unmounted(const char *mount, char query[NAME_MAX + 1], const struct ccoup_settings *settings,
                                  const char *hash, int is_check) {
  static const char why[] = "this view was printed before mounting, so it cannot be saved in the mount\n";
  char path[PATH_MAX];
  struct ccoup_buf text = {0}, reason = {0};
  if (is_check) {
    ccoup_print_refused(why);
    return 1;
  }
  fputs(why, stderr);
  int found = ccoup_find_query(query, hash, &reason);
  if (found < 0) {
    fprintf(stderr, "%s\n", strerror(-found));
  } else if (!found) {
    fputs(reason.data, stderr);
  }
  if (found > 0 && ccoup_view_path(path, query, settings)) {
    int rc = ccoup_read_mounted(&text, mount, path);
    if (rc) {
      fprintf(stderr, "%s%s: %s\n", mount, path, strerror(-rc));
    } else {
      ccoup_print_current(&text);
    }
  }
  free(text.data);
  free(reason.data);
  return 1;
}
