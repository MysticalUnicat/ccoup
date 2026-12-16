// ccoup
#pragma once
#include <limits.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include "ccoup/global_ccoup_db.h"
#include "ccoup/struct_ccoup_dep.h"
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "function_ccoup_add_decl.h"
#include "function_ccoup_add_use.h"
#include "function_ccoup_clear.h"
#include "function_ccoup_db_prepare.h"
#include "function_ccoup_grow.h"
#include "function_ccoup_known_type.h"
/* Fill in an empty entry from the cache, if it is there. ccoup_is_current() still has
 * to be asked. */
static void ccoup_load_entry(struct ccoup_entry *e, const char *kind, const char *project) {
  if (!ccoup_db) {
    return;
  }
  sqlite3_stmt *s = ccoup_db_prepare("SELECT id, result, parsed, parsed_ns FROM file WHERE kind = ? AND path = ?");
  sqlite3_bind_text(s, 1, kind, -1, SQLITE_STATIC);
  sqlite3_bind_text(s, 2, e->file, -1, SQLITE_STATIC);
  int64_t id = -1;
  if (sqlite3_step(s) == SQLITE_ROW) {
    id = sqlite3_column_int64(s, 0);
    e->result = sqlite3_column_int(s, 1);
    e->parsed = (struct timespec){sqlite3_column_int64(s, 2), sqlite3_column_int64(s, 3)};
  }
  sqlite3_finalize(s);
  if (id < 0) {
    return;
  }
  int rc;
  s = ccoup_db_prepare("SELECT * FROM decl WHERE file = ? ORDER BY rowid");
  sqlite3_bind_int64(s, 1, id);
  while ((rc = sqlite3_step(s)) == SQLITE_ROW) {
    ccoup_add_decl(e, &(struct ccoup_parsed_decl){
                        .type = ccoup_known_type((const char *)sqlite3_column_text(s, 1)),
                        .name = (const char *)sqlite3_column_text(s, 2),
                        .first_line = sqlite3_column_int(s, 3),
                        .last_line = sqlite3_column_int(s, 4),
                        .is_definition = sqlite3_column_int(s, 5),
                        .is_static = sqlite3_column_int(s, 6),
                      });
  }
  e->out_of_memory |= rc != SQLITE_DONE;
  sqlite3_finalize(s);
  s = ccoup_db_prepare("SELECT * FROM use WHERE file = ? ORDER BY rowid");
  sqlite3_bind_int64(s, 1, id);
  while ((rc = sqlite3_step(s)) == SQLITE_ROW) {
    ccoup_add_use(e, ccoup_known_type((const char *)sqlite3_column_text(s, 1)), (const char *)sqlite3_column_text(s, 2),
                  (const char *)sqlite3_column_text(s, 3), sqlite3_column_int(s, 4));
  }
  e->out_of_memory |= rc != SQLITE_DONE;
  sqlite3_finalize(s);
  s = ccoup_db_prepare("SELECT * FROM dep WHERE file = ? ORDER BY rowid");
  sqlite3_bind_int64(s, 1, id);
  while ((rc = sqlite3_step(s)) == SQLITE_ROW) {
    const char *stored = (const char *)sqlite3_column_text(s, 1);
    char path[PATH_MAX];
    int in_project = strncmp(stored, "./", 2) == 0;
    snprintf(path, sizeof path, "%s%s", in_project ? project : "", in_project ? stored + 1 : stored);
    struct ccoup_dep d = {.path = strdup(path)};
    if (!d.path || !ccoup_grow((void **)&e->deps, e->n_deps, &e->cap_deps, sizeof d)) {
      free(d.path);
      e->out_of_memory = 1;
      break;
    }
    d.st.st_dev = (dev_t)sqlite3_column_int64(s, 2);
    d.st.st_ino = (ino_t)sqlite3_column_int64(s, 3);
    d.st.st_size = sqlite3_column_int64(s, 4);
    d.st.st_mtim = (struct timespec){sqlite3_column_int64(s, 5), sqlite3_column_int64(s, 6)};
    d.st.st_ctim = (struct timespec){sqlite3_column_int64(s, 7), sqlite3_column_int64(s, 8)};
    e->deps[e->n_deps++] = d;
  }
  e->out_of_memory |= rc != SQLITE_DONE;
  sqlite3_finalize(s);
  e->is_loaded = 1;
  if (e->out_of_memory) { /* as if it was not there */
    ccoup_clear(e);
  }
}
