// ccoup
#pragma once
#include "ccoup/struct_ccoup_entry.h"
#include "function_ccoup_is_typedef.h"
static int ccoup_is_typedef_use(void *arg, const char *name)
{
    return ccoup_is_typedef(((struct ccoup_entry *)arg)->names, name);
}
