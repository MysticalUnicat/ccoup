// ccoup
#pragma once
#include <sqlite3.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/global_ccoup_db.h"
#include "ccoup/global_ccoup_n_project_defines.h"
#include "ccoup/global_ccoup_project_defines.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_adopt_defines.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_close_db.h"
#include "function_ccoup_db_meta.h"
#include "function_ccoup_db_prepare.h"
#include "function_ccoup_db_put.h"
#include "function_ccoup_db_version.h"
#include "function_ccoup_open_db_file.h"
/* Open the cache. It is only there to save time: if it cannot be used, ccoup_db stays
 * NULL and files are parsed as needed. */
static void ccoup_open_db(enum ccoup_db_mode mode) {
  static const char tables[] =
    "BEGIN IMMEDIATE;"
    "CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT);"
    "CREATE TABLE file (id INTEGER PRIMARY KEY, kind TEXT, path TEXT, result INTEGER, parsed INTEGER,"
    " parsed_ns INTEGER, UNIQUE (kind, path));"
    "CREATE TABLE decl (file INTEGER, type TEXT, name TEXT, first_line INTEGER, last_line INTEGER,"
    " is_definition INTEGER, is_static INTEGER);"
    "CREATE TABLE use (file INTEGER, type TEXT, name TEXT, path TEXT, line INTEGER);"
    "CREATE TABLE dep (file INTEGER, path TEXT, dev INTEGER, ino INTEGER, size INTEGER, mtime INTEGER,"
    " mtime_ns INTEGER, ctime INTEGER, ctime_ns INTEGER);"
    "CREATE INDEX decl_file ON decl (file);"
    "CREATE INDEX use_file ON use (file);"
    "CREATE INDEX dep_file ON dep (file);";
  char version[64];
  struct ccoup_buf defines = {0}, old_version = {0}, old_defines = {0};
  ccoup_db_version(version);
  int bad = ccoup_buf_str(&defines, "");
  for (size_t i = 0; i < ccoup_n_project_defines; i++) {
    bad |= ccoup_buf_printf(&defines, "%s\n", ccoup_project_defines[i]);
  }
  int rc = SQLITE_OK, is_new = mode == CCOUP_DB_MOUNT;
  if (!bad && !is_new) {
    rc = ccoup_open_db_file();
    rc = rc ? rc : ccoup_db_meta("version", &old_version);
    if (rc == SQLITE_BUSY || rc == SQLITE_CANTOPEN || rc == SQLITE_NOMEM) {
      bad = 1; /* in use, or the project is read-only */
    } else if (rc != SQLITE_ROW || strcmp(old_version.data, version) != 0 ||
               ccoup_db_meta("defines", &old_defines) != SQLITE_ROW) {
      is_new = 1;
    } else if (strcmp(old_defines.data, defines.data) != 0) {
      if (mode == CCOUP_DB_SHARE) {
        bad = 1;
      } else if (!defines.len) {
        ccoup_adopt_defines(old_defines.data);
      } else {
        is_new = 1;
      }
    }
  }
  if (!bad && is_new) {
    /* A new file: whoever still has the old one open can go on using that. */
    ccoup_close_db();
    unlinkat(ccoup_root_fd, ".ccoup-cache.db", 0);
    unlinkat(ccoup_root_fd, ".ccoup-cache.db-journal", 0);
    bad = ccoup_open_db_file() != SQLITE_OK;
    if (!bad && mode == CCOUP_DB_MOUNT) {
      sqlite3_exec(ccoup_db, "PRAGMA locking_mode = EXCLUSIVE", NULL, NULL, NULL);
    }
    bad = bad || sqlite3_exec(ccoup_db, tables, NULL, NULL, NULL) != SQLITE_OK;
    sqlite3_stmt *s = bad ? NULL : ccoup_db_prepare("INSERT INTO meta VALUES (?, ?)");
    bad = bad || !ccoup_db_put(s, "ss", "version", version) || !ccoup_db_put(s, "ss", "defines", defines.data);
    sqlite3_finalize(s);
    bad = bad || sqlite3_exec(ccoup_db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK;
  }
  if (bad) {
    ccoup_close_db();
  } else {
    sqlite3_exec(ccoup_db, "PRAGMA synchronous = OFF", NULL, NULL, NULL);
    sqlite3_busy_timeout(ccoup_db, 300); /* for others like this one */
  }
  free(defines.data);
  free(old_version.data);
  free(old_defines.data);
}
