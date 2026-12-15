// ccoup
#pragma once
#include <stdint.h>
/* A file a view shows a part of. */
struct ccoup_view_file {
    char *path;
    uint64_t state; /* from ccoup_file_state() */
};
