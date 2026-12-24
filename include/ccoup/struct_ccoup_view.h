// ccoup
#pragma once
#include <stddef.h>
#include <time.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_settings.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "ccoup/struct_ccoup_view_file.h"
/* A view that was read, and may be saved. */
struct ccoup_view {
  struct ccoup_view *next;
  char id[9];
  char *query; /* "<query type> <name>", "module <name>" or "src" */
  struct ccoup_settings settings;
  struct ccoup_buf text; /* as last read or saved */
  struct ccoup_view_block *blocks;
  size_t n_blocks, cap_blocks;
  struct ccoup_view_file *files;
  size_t n_files, cap_files;
  struct timespec mtime; /* of the newest file */
  char *failed;          /* what could not be saved, or NULL */
  char *reason;
  char *report;  /* what the last save did, or NULL */
  char *checked; /* what the last check found that a save would do, or NULL */
};
