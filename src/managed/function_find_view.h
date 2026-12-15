// ccoup
#pragma once
#include <string.h>
#include "ccoup/global_views.h"
#include "ccoup/struct_view.h"
static struct view *find_view(const char *id)
{
    struct view *v = views;
    while (v && strcmp(v->id, id) != 0)
        v = v->next;
    return v;
}
