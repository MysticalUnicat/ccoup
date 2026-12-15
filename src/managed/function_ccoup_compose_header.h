// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_append_decl_text.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_code_until.h"
#include "function_ccoup_compose.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_same_code.h"
#include "function_ccoup_signature.h"
/* Plan the header of a non-static function or global, if it has to change. */
static int ccoup_compose_header(struct ccoup_edit *e, struct ccoup_change_list *plan,
                                struct ccoup_buf *reason)
{
    struct ccoup_buf new = {0}, before = {0}, file = {0}, text = {0}, out = {0},
                     errors = {0};
    struct ccoup_include_list l = {.project = ccoup_project_path, .plan = plan};
    int rc = 0, known = ccoup_signature(&new, e->type, e->text);
    if (e->old_header[0])
        ccoup_read_file(&file, ccoup_root_fd, e->old_header);
    if (!known) {
        /* Not now, then. The old one stays, maybe under a new name. */
        if (!file.len || strcmp(e->header, e->old_header) != 0)
            rc = ccoup_change_set(plan, e->header, NULL);
        else
            rc = ccoup_change_set(plan, e->header, file.data);
        goto done;
    }
    if (e->old && file.len && strcmp(e->header, e->old_header) == 0 &&
        ccoup_signature(&before, e->old->type, e->old->text) &&
        ccoup_same_code(before.data, new.data)) {
        rc = ccoup_change_set(plan, e->header, file.data);
        goto done;
    }
    /* Keep the comment in front of the old declaration. */
    rc = ccoup_buf_str(&text, "");
    if (!rc && file.len)
        rc = ccoup_append_decl_text(&text, file.data, file.len);
    if (!rc) {
        const char *code = ccoup_code_start(text.data),
                   *end = ccoup_code_until(code, ";");
        if (*code && (!end || *ccoup_code_start(end + 1))) {
            ccoup_buf_printf(reason,
                             "%s declares more than %s; change it by hand first\n",
                             e->old_header, e->name);
            rc = -EINVAL;
        }
        text.len = (size_t)(code - text.data);
    }
    if (!rc)
        rc = ccoup_buf_str(&text, new.data);
    if (!rc)
        rc = ccoup_compose(&l, &out, &errors, e->header, &file, text.data);
    if (!rc)
        rc = ccoup_change_set(plan, e->header, out.data);
done:
    ccoup_free_include_list(&l);
    free(new.data);
    free(before.data);
    free(file.data);
    free(text.data);
    free(out.data);
    free(errors.data);
    return rc;
}
