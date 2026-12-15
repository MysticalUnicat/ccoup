// ccoup
#pragma once
#include <stddef.h>
#include "function_ccoup_buf_add.h"
static void ccoup_add_message(void *arg, const char *text, size_t len)
{
    ccoup_buf_add(arg, text, len); /* a message cut short is better than none */
}
