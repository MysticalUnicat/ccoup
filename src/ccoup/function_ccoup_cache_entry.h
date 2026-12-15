// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_entry.h"
/* Find or add the entry of a file. Returns NULL if out of memory. */
static struct ccoup_entry *ccoup_cache_entry(struct ccoup_entry **cache, const char *file)
{
    struct ccoup_entry *e = *cache;
    while (e && strcmp(e->file, file) != 0)
        e = e->next;
    if (e)
        return e;
    e = calloc(1, sizeof *e);
    if (!e || !(e->file = strdup(file))) {
        free(e);
        return NULL;
    }
    e->next = *cache;
    *cache = e;
    return e;
}
