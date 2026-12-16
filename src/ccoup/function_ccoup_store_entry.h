// ccoup
#pragma once
#include <limits.h>
#include <sqlite3.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include "ccoup/global_ccoup_db.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "ccoup/struct_ccoup_use.h"
#include "function_ccoup_db_prepare.h"
#include "function_ccoup_db_put.h"
#include "function_ccoup_skip_dir.h"
/* Write what was found in a file to the cache. kind is "decls" or "uses". It does
 * not matter much if this fails: the file is parsed again then. */
static void ccoup_store_entry(const struct ccoup_entry *e, const char *kind, const char *project) {
  static const char *const tables[] = {"decl", "use", "dep"};
  char sql[128];
  if (!ccoup_db || sqlite3_exec(ccoup_db, "BEGIN IMMEDIATE", NULL, NULL, NULL) != SQLITE_OK) {
    return;
  }
  int ok = 1;
  for (int i = 0; ok && i < 3; i++) {
    snprintf(sql, sizeof sql, "DELETE FROM %s WHERE file = (SELECT id FROM file WHERE kind = ? AND path = ?)",
             tables[i]);
    sqlite3_stmt *s = ccoup_db_prepare(sql);
    ok = ccoup_db_put(s, "ss", kind, e->file);
    sqlite3_finalize(s);
  }
  sqlite3_stmt *file = ccoup_db_prepare("INSERT OR REPLACE INTO file (kind, path, result, parsed, parsed_ns) "
                                        "VALUES (?, ?, ?, ?, ?)");
  ok = ok && ccoup_db_put(file, "ssiii", kind, e->file, (int64_t)e->result, (int64_t)e->parsed.tv_sec,
                          (int64_t)e->parsed.tv_nsec);
  sqlite3_finalize(file);
  int64_t id = sqlite3_last_insert_rowid(ccoup_db);
  sqlite3_stmt *decl = ccoup_db_prepare("INSERT INTO decl VALUES (?, ?, ?, ?, ?, ?, ?)");
  for (size_t i = 0; ok && i < e->n_decls; i++) {
    const struct ccoup_parsed_decl *d = &e->decls[i];
    ok = ccoup_db_put(decl, "issiiii", id, d->type, d->name, (int64_t)d->first_line, (int64_t)d->last_line,
                      (int64_t)d->is_definition, (int64_t)d->is_static);
  }
  sqlite3_finalize(decl);
  sqlite3_stmt *use = ccoup_db_prepare("INSERT INTO use VALUES (?, ?, ?, ?, ?)");
  for (size_t i = 0; ok && i < e->n_uses; i++) {
    const struct ccoup_use *u = &e->uses[i];
    ok = ccoup_db_put(use, "isssi", id, u->type, u->name, u->path, (int64_t)u->line);
  }
  sqlite3_finalize(use);
  sqlite3_stmt *dep = ccoup_db_prepare("INSERT INTO dep VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
  for (size_t i = 0; ok && i < e->n_deps; i++) {
    const struct stat *st = &e->deps[i].st;
    char path[PATH_MAX];
    const char *in_project = ccoup_skip_dir(e->deps[i].path, project);
    snprintf(path, sizeof path, "%s%s", in_project ? "./" : "", in_project ? in_project : e->deps[i].path);
    ok = ccoup_db_put(dep, "isiiiiiii", id, path, (int64_t)st->st_dev, (int64_t)st->st_ino, (int64_t)st->st_size,
                      (int64_t)st->st_mtim.tv_sec, (int64_t)st->st_mtim.tv_nsec, (int64_t)st->st_ctim.tv_sec,
                      (int64_t)st->st_ctim.tv_nsec);
  }
  sqlite3_finalize(dep);
  if (!ok || sqlite3_exec(ccoup_db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK) {
    sqlite3_exec(ccoup_db, "ROLLBACK", NULL, NULL, NULL);
  }
}
