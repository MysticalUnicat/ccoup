// ccoup
#pragma once
#include <sqlite3.h>
#include <stddef.h>
#include "ccoup/global_ccoup_db.h"
static void ccoup_close_db(void) {
  sqlite3_close(ccoup_db);
  ccoup_db = NULL;
}
