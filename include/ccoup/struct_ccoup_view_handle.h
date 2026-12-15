// ccoup
#pragma once
#include "ccoup/struct_ccoup_buf.h"
/* An open file under /query. */
struct ccoup_view_handle {
    struct ccoup_buf b;
    int is_writable;
    int is_dirty; /* written to since it was last saved */
    int rc;       /* of the last save */
};
