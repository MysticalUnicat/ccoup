// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_code_start.h"
/* Put comments in front of the declaration in a planned header. */
static int ccoup_add_docs(struct ccoup_change_list *plan, const char *header,
                          const char *docs)
{
    const struct ccoup_change *c = ccoup_change_find(plan, header);
    const char *code = c && c->text ? ccoup_code_start(c->text) : NULL;
    struct ccoup_buf out = {0};
    int rc = 0;
    if (!code || !docs || !*docs || strstr(c->text, docs))
        return 0;
    rc = ccoup_buf_add(&out, c->text, (size_t)(code - c->text));
    if (!rc)
        rc = ccoup_buf_str(&out, docs);
    if (!rc)
        rc = ccoup_buf_str(&out, code);
    if (!rc)
        rc = ccoup_change_set(plan, header, out.data);
    free(out.data);
    return rc;
}
