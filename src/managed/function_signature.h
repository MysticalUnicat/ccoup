// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
#include "function_buf_str.h"
#include "function_code_start.h"
#include "function_code_until.h"
#include "function_skip_word.h"
/* Append what the header of a function or global has to say: the text of its
 * definition up to the body or value. Returns 0 if that cannot be found. */
static int signature(struct buf *out, const char *type, const char *text)
{
    int is_function = strcmp(type, "function") == 0;
    const char *s = code_start(text);
    const char *end = code_until(s, is_function ? "{;" : "=;{");
    if (!end || end == s || (is_function ? *end != '{' : *end == '{'))
        return 0;
    while (end > s && isspace((unsigned char)end[-1]))
        end--;
    if (!is_function && !skip_word(s, end, "extern") && buf_str(out, "extern "))
        return 0;
    return !buf_add(out, s, (size_t)(end - s)) && !buf_str(out, ";\n");
}
