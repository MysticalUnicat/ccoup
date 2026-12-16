// ccoup
#pragma once
#include <limits.h>
#include <sqlite3.h>
#include <stddef.h>
#include <stdio.h>
#include "ccoup/global_ccoup_db.h"
#include "ccoup/global_ccoup_project_path.h"
#include "function_ccoup_db_full_path.h"
/* Open .ccoup-cache.db in the project, and make it if it is not there. */
static int ccoup_open_db_file(void) {
  static sqlite3_vfs vfs;
  char path[PATH_MAX + 32];
  if (!vfs.zName) {
    vfs = *sqlite3_vfs_find(NULL);
    vfs.pNext = NULL;
    vfs.zName = "ccoup";
    vfs.xFullPathname = ccoup_db_full_path;
    sqlite3_vfs_register(&vfs, 0);
  }
  snprintf(path, sizeof path, "%s/.ccoup-cache.db", ccoup_project_path);
  int rc = sqlite3_open_v2(path, &ccoup_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, "ccoup");
  sqlite3_busy_timeout(ccoup_db, 20); /* a mount never lets go */
  return rc;
}
