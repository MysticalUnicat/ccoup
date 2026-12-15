// ccoup
#pragma once
#include "ccoup/global_ccoup_views.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_free_view.h"
/* Put a view at the front of the list, and forget those used longest ago. */
static void ccoup_keep_view(struct ccoup_view *v)
{
    struct ccoup_view **p = &ccoup_views;
    while (*p && *p != v)
        p = &(*p)->next;
    if (*p)
        *p = v->next;
    v->next = ccoup_views;
    ccoup_views = v;
    int n = 0;
    for (p = &ccoup_views; *p && n < 500; p = &(*p)->next)
        n++;
    while (*p) {
        struct ccoup_view *old = *p;
        *p = old->next;
        ccoup_free_view(old);
    }
}
