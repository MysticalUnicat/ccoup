// ccoup
#pragma once
#include <sqlite3.h>
#include <stdarg.h>
#include <stdint.h>
/* Run a statement with these values: 's' for a string or NULL, 'i' for an integer.
 * Returns whether that worked. It can be run again after. */
static int ccoup_db_put(sqlite3_stmt *s, const char *types, ...) {
  va_list ap;
  int rc = SQLITE_OK;
  va_start(ap, types);
  for (int i = 0; s && types[i]; i++) {
    int bad = types[i] == 's' ? sqlite3_bind_text(s, i + 1, va_arg(ap, const char *), -1, SQLITE_TRANSIENT)
                              : sqlite3_bind_int64(s, i + 1, va_arg(ap, int64_t));
    rc = rc ? rc : bad;
  }
  va_end(ap);
  if (!s || rc) {
    return 0;
  }
  while ((rc = sqlite3_step(s)) == SQLITE_ROW)
    ;
  sqlite3_reset(s);
  return rc == SQLITE_DONE;
}
