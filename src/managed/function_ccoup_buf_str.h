// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
static int ccoup_buf_str(struct ccoup_buf *b, const char *s)
{
    return ccoup_buf_add(b, s, strlen(s));
}
