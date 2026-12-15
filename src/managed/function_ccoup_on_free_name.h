// ccoup
#pragma once
#include "ccoup/global_ccoup_free_type_names.h"
#include "ccoup/struct_ccoup_request.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "function_ccoup_has_word.h"
static void ccoup_on_free_name(void *arg, enum c2mir_free_kind kind, const char *name)
{
    struct ccoup_request *r = arg;
    if (ccoup_has_word(r->text, name)) /* else it came out of a macro */
        r->options->free_name(r->options->arg, ccoup_free_type_names[kind], name);
}
