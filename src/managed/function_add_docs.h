// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "function_buf_add.h"
#include "function_buf_str.h"
#include "function_change_find.h"
#include "function_change_set.h"
#include "function_code_start.h"
/* Put comments in front of the declaration in a planned header. */
static int add_docs(struct change_list *plan, const char *header, const char *docs)
{
    const struct change *c = change_find(plan, header);
    const char *code = c && c->text ? code_start(c->text) : NULL;
    struct buf out = {0};
    int rc = 0;
    if (!code || !docs || !*docs || strstr(c->text, docs))
        return 0;
    rc = buf_add(&out, c->text, (size_t)(code - c->text));
    if (!rc)
        rc = buf_str(&out, docs);
    if (!rc)
        rc = buf_str(&out, code);
    if (!rc)
        rc = change_set(plan, header, out.data);
    free(out.data);
    return rc;
}
