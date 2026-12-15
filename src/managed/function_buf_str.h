// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
static int buf_str(struct buf *b, const char *s) { return buf_add(b, s, strlen(s)); }
