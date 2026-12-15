// ccoup
#pragma once
#include <stddef.h>
static void discard(void *arg, const char *text, size_t len)
{
    (void)arg, (void)text, (void)len;
}
