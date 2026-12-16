// ccoup
#pragma once
#include <stddef.h>
#include <sys/stat.h>
#include <time.h>
#include "ccoup/global_ccoup_last_change.h"
#include "ccoup/struct_ccoup_entry.h"
#include "function_ccoup_is_header_found.h"
#include "function_ccoup_seconds.h"
static int ccoup_is_current(const struct ccoup_entry *e) {
  struct timespec now;
  clock_gettime(CLOCK_REALTIME, &now);
  for (size_t i = 0; i < e->n_deps; i++) {
    const struct stat *a = &e->deps[i].st;
    struct stat b;
    if (a->st_ino == 0 && e->is_loaded) {
      if (ccoup_is_header_found(e->file, e->deps[i].path)) {
        return 0;
      }
      continue;
    }
    if (a->st_ino == 0) { /* a missing header: look again now and then */
      if (ccoup_seconds(e->parsed, ccoup_last_change) >= 0 || ccoup_seconds(e->parsed, now) > 2 ||
          ccoup_seconds(e->parsed, now) < 0) {
        return 0;
      }
      continue;
    }
    if (stat(e->deps[i].path, &b) != 0 || a->st_ino != b.st_ino || a->st_dev != b.st_dev || a->st_size != b.st_size ||
        ccoup_seconds(a->st_mtim, b.st_mtim) != 0 || ccoup_seconds(a->st_ctim, b.st_ctim) != 0) {
      return 0;
    }
    /* Timestamps are coarse, so a change just after one this recent
     * could go unseen. */
    if (ccoup_seconds(a->st_ctim, e->parsed) < 0.05) {
      return 0;
    }
  }
  return e->n_deps > 0;
}
