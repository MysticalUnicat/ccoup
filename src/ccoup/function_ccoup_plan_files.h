// ccoup
#pragma once
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_check.h"
#include "ccoup/struct_ccoup_planned_file.h"
#include "function_ccoup_nearest_dir.h"
/* Work out which files the planned changes are about. */
static int ccoup_plan_files(struct ccoup_check *c, const struct ccoup_change_list *plan) {
  c->files = calloc(plan->n + 1, sizeof *c->files);
  if (!c->files) {
    return -ENOMEM;
  }
  for (; c->n_files < plan->n; c->n_files++) {
    struct stat st;
    const struct ccoup_change *change = &plan->v[c->n_files];
    const char *rest = ccoup_nearest_dir(&st, ccoup_root_fd, change->path);
    c->files[c->n_files] = (struct ccoup_planned_file){change, st.st_dev, st.st_ino, rest};
  }
  return 0;
}
