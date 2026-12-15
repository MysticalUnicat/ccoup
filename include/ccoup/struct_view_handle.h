// ccoup
#pragma once
#include "ccoup/struct_buf.h"
/* An open file under /query. */
struct view_handle {
    struct buf b;
    int is_writable;
    int is_dirty; /* written to since it was last saved */
    int rc;       /* of the last save */
};
