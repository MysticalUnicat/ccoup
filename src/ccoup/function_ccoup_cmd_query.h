// ccoup
#pragma once
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_close_db.h"
#include "function_ccoup_find_mount.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_new_view.h"
#include "function_ccoup_open_db.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_virtual_kind.h"
/* Print a view. It comes from where the project is mounted, if it is: that is fast,
 * and the view can be saved there. name is NULL for "src". */
static int ccoup_cmd_query(const char *project, const char *type, const char *name) {
  char path[PATH_MAX], rest[NAME_MAX + 1], mount[PATH_MAX];
  struct ccoup_buf text = {0};
  int n = !name                     ? snprintf(path, sizeof path, "/%s.c", type)
          : !strcmp(type, "module") ? snprintf(path, sizeof path, "/src/%s.c", name)
                                    : snprintf(path, sizeof path, "/query/%s/%s.c", type, name);
  if (n >= (int)sizeof path || ccoup_virtual_kind(path, rest, sizeof rest) != CCOUP_V_VIEW) {
    fprintf(stderr, "there is no query \"%s%s%s\"\n", type, name ? " " : "", name ? name : "");
    return 2;
  }
  size_t len = ccoup_find_mount(mount, sizeof mount, project) ? strlen(mount) : 0;
  if (len && snprintf(mount + len, sizeof mount - len, "%s", path) < (int)(sizeof mount - len) &&
      ccoup_read_file(&text, AT_FDCWD, mount) == 0) {
    fwrite(text.data, 1, text.len, stdout);
    free(text.data);
    return 0;
  }
  free(text.data);
  ccoup_open_db(CCOUP_DB_QUERY);
  int rc;
  struct ccoup_view *v = ccoup_new_view(rest, "00000000", &rc);
  if (v) {
    n = (int)strcspn(v->text.data, ")");
    printf("%.*s, not mounted, so it cannot be saved%s", n, v->text.data, v->text.data + n);
  } else {
    fprintf(stderr, "%s: %s\n", project, strerror(-rc));
  }
  ccoup_free_view(v);
  ccoup_close_db();
  return rc != 0;
}
