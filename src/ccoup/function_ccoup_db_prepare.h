// ccoup
#pragma once
#include <sqlite3.h>
#include <stddef.h>
#include "ccoup/global_ccoup_db.h"
static sqlite3_stmt *ccoup_db_prepare(const char *sql) {
  sqlite3_stmt *s = NULL;
  sqlite3_prepare_v2(ccoup_db, sql, -1, &s, NULL);
  return s;
}
