// ccoup
#pragma once
#include <stdio.h>
/* Feed a string to MIR; arg points to the place in it. */
static int ccoup_next_char(void *arg)
{
    const char **s = arg;
    return **s ? (unsigned char)*(*s)++ : EOF;
}
