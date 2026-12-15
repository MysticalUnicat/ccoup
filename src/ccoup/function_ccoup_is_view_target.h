// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_view.h"
/* Whether a view is about what uses a declaration with this name. */
static int ccoup_is_view_target(const struct ccoup_view *v, const char *name)
{
    return strncmp(v->query, "depends_on ", 11) == 0 && strcmp(v->query + 11, name) == 0;
}
