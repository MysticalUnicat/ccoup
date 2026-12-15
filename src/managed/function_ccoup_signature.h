// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_code_until.h"
#include "function_ccoup_skip_word.h"
/* Append what the header of a function or global has to say: the text of its
 * definition up to the body or value. Returns 0 if that cannot be found. */
static int ccoup_signature(struct ccoup_buf *out, const char *type, const char *text)
{
    int is_function = strcmp(type, "function") == 0;
    const char *s = ccoup_code_start(text);
    const char *end = ccoup_code_until(s, is_function ? "{;" : "=;{");
    if (!end || end == s || (is_function ? *end != '{' : *end == '{'))
        return 0;
    while (end > s && isspace((unsigned char)end[-1]))
        end--;
    if (!is_function && !ccoup_skip_word(s, end, "extern") &&
        ccoup_buf_str(out, "extern "))
        return 0;
    return !ccoup_buf_add(out, s, (size_t)(end - s)) && !ccoup_buf_str(out, ";\n");
}
