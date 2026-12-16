// ccoup
#pragma once
#include <sqlite3.h>
#include <stddef.h>
#include <stdio.h>
/* For SQLite, which otherwise finds out where /proc/self/fd/<n> leads. That could
 * be below a mount of ours. */
static int ccoup_db_full_path(sqlite3_vfs *vfs, const char *path, int size, char *out) {
  (void)vfs;
  snprintf(out, (size_t)size, "%s", path);
  return SQLITE_OK;
}
