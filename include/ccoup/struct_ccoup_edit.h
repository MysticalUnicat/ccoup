// ccoup
#pragma once
#include <limits.h>
#include "ccoup/struct_ccoup_view_block.h"
/* A declaration being saved. */
struct ccoup_edit {
    struct ccoup_view_block *old; /* NULL if new */
    const char *marker, *text;
    char module[NAME_MAX + 1]; /* to put it in */
    char type[16], name[NAME_MAX + 1];
    int is_static;
    int is_moved; /* its name or place changes, or it is new */
    char path[PATH_MAX];
    char header[PATH_MAX], old_header[PATH_MAX]; /* empty if none */
};
