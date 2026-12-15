// ccoup
#pragma once
#include <stddef.h>
#include <stdint.h>
/* FNV-1a */
static uint64_t ccoup_text_hash(const char *s, size_t n)
{
    uint64_t h = 0xcbf29ce484222325;
    for (size_t i = 0; i < n; i++)
        h = (h ^ (unsigned char)s[i]) * 0x100000001b3;
    return h;
}
