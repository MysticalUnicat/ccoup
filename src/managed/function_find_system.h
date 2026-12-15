// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/global_system_headers.h"
#include "ccoup/struct_system_header.h"
#include "function_has_word.h"
/* The system header to include for a name, or NULL. */
static const char *find_system(const char *name, int is_typedef)
{
    for (const struct system_header *h = system_headers; h->path; h++)
        if (has_word(is_typedef ? h->typedefs : h->names, name))
            return h->path;
    return NULL;
}
