// ccoup
#pragma once
#include "ccoup/global_views.h"
#include "ccoup/struct_view.h"
#include "function_free_view.h"
/* Put a view at the front of the list, and forget those used longest ago. */
static void keep_view(struct view *v)
{
    struct view **p = &views;
    while (*p && *p != v)
        p = &(*p)->next;
    if (*p)
        *p = v->next;
    v->next = views;
    views = v;
    int n = 0;
    for (p = &views; *p && n < 500; p = &(*p)->next)
        n++;
    while (*p) {
        struct view *old = *p;
        *p = old->next;
        free_view(old);
    }
}
