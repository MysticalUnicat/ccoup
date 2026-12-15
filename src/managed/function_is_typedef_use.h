// ccoup
#pragma once
#include "ccoup/struct_entry.h"
#include "function_is_typedef.h"
static int is_typedef_use(void *arg, const char *name)
{
    return is_typedef(((struct entry *)arg)->names, name);
}
