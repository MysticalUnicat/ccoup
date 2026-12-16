// ccoup
#pragma once
#include <stdio.h>
#include <sys/stat.h>
#include "ccoup/global_ccoup_root_fd.h"
/* A text that is the same for every way to get to a project directory. */
static int ccoup_project_id(char out[64]) {
  struct stat st;
  if (fstat(ccoup_root_fd, &st) != 0) {
    return 0;
  }
  snprintf(out, 64, "project %llu:%llu", (unsigned long long)st.st_dev, (unsigned long long)st.st_ino);
  return 1;
}
