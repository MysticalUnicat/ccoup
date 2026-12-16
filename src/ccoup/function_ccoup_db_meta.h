// ccoup
#pragma once
#include <sqlite3.h>
#include <stddef.h>
#include "ccoup/global_ccoup_db.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_str.h"
/* Read a value about the cache itself. Returns what SQLite does: SQLITE_ROW if it is
 * there, SQLITE_BUSY if another Ccoup has the cache to itself. */
static int ccoup_db_meta(const char *key, struct ccoup_buf *out) {
  sqlite3_stmt *s = NULL;
  int rc = sqlite3_prepare_v2(ccoup_db, "SELECT value FROM meta WHERE key = ?", -1, &s, NULL);
  if (rc == SQLITE_OK) {
    sqlite3_bind_text(s, 1, key, -1, SQLITE_STATIC);
    rc = sqlite3_step(s);
  }
  if (rc == SQLITE_ROW && ccoup_buf_str(out, (const char *)sqlite3_column_text(s, 0))) {
    rc = SQLITE_NOMEM;
  }
  sqlite3_finalize(s);
  return rc;
}
