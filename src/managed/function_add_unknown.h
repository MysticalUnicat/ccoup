// ccoup
#pragma once
#include "ccoup/struct_parsed_ref.h"
#include "function_buf_printf.h"
/* Add a message if a use is of something that nothing declares. */
static void add_unknown(void *arg, const struct parsed_ref *r)
{
    if (!r->path && !r->is_tag) /* C does not mind unknown structs */
        buf_printf(arg, "nothing declares %s\n", r->name);
}
