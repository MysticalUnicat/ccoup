// ccoup
#pragma once
#include "ccoup/global_free_type_names.h"
#include "ccoup/struct_request.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "function_has_word.h"
static void on_free_name(void *arg, enum c2mir_free_kind kind, const char *name)
{
    struct request *r = arg;
    if (has_word(r->text, name)) /* else it came out of a macro */
        r->options->free_name(r->options->arg, free_type_names[kind], name);
}
