// ccoup
#pragma once
#include <stddef.h>
#include "function_buf_add.h"
static void add_message(void *arg, const char *text, size_t len)
{
    buf_add(arg, text, len); /* a message cut short is better than none */
}
