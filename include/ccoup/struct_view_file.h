// ccoup
#pragma once
#include <stdint.h>
/* A file a view shows a part of. */
struct view_file {
    char *path;
    uint64_t state; /* from file_state() */
};
