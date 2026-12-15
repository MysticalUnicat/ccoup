// ccoup
#pragma once
#include <string.h>
#include "ccoup/global_ccoup_views.h"
#include "ccoup/struct_ccoup_view.h"
static struct ccoup_view *ccoup_find_view(const char *id)
{
    struct ccoup_view *v = ccoup_views;
    while (v && strcmp(v->id, id) != 0)
        v = v->next;
    return v;
}
