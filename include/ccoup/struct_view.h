// ccoup
#pragma once
#include <stddef.h>
#include <time.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view_block.h"
#include "ccoup/struct_view_file.h"
/* A view that was read, and may be saved. */
struct view {
    struct view *next;
    char id[9];
    char *query; /* "<query type> <name>" or "managed" */
    struct buf text; /* as last read or saved */
    struct view_block *blocks;
    size_t n_blocks, cap_blocks;
    struct view_file *files;
    size_t n_files, cap_files;
    struct timespec mtime; /* of the newest file */
    char *failed; /* what could not be saved, or NULL */
    char *reason;
};
