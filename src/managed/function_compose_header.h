// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_edit.h"
#include "ccoup/struct_include_list.h"
#include "function_append_decl_text.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_change_set.h"
#include "function_code_start.h"
#include "function_code_until.h"
#include "function_compose.h"
#include "function_free_include_list.h"
#include "function_read_file.h"
#include "function_same_code.h"
#include "function_signature.h"
/* Plan the header of a non-static function or global, if it has to change. */
static int compose_header(struct edit *e, struct change_list *plan, struct buf *reason)
{
    struct buf new = {0}, before = {0}, file = {0}, text = {0}, out = {0}, errors = {0};
    struct include_list l = {.project = project_path, .plan = plan};
    int rc = 0, known = signature(&new, e->type, e->text);
    if (e->old_header[0])
        read_file(&file, root_fd, e->old_header);
    if (!known) {
        /* Not now, then. The old one stays, maybe under a new name. */
        if (!file.len || strcmp(e->header, e->old_header) != 0)
            rc = change_set(plan, e->header, NULL);
        else
            rc = change_set(plan, e->header, file.data);
        goto done;
    }
    if (e->old && file.len && strcmp(e->header, e->old_header) == 0 &&
        signature(&before, e->old->type, e->old->text) &&
        same_code(before.data, new.data)) {
        rc = change_set(plan, e->header, file.data);
        goto done;
    }
    /* Keep the comment in front of the old declaration. */
    rc = buf_str(&text, "");
    if (!rc && file.len)
        rc = append_decl_text(&text, file.data, file.len);
    if (!rc) {
        const char *code = code_start(text.data), *end = code_until(code, ";");
        if (*code && (!end || *code_start(end + 1))) {
            buf_printf(reason, "%s declares more than %s; change it by hand first\n",
                       e->old_header, e->name);
            rc = -EINVAL;
        }
        text.len = (size_t)(code - text.data);
    }
    if (!rc)
        rc = buf_str(&text, new.data);
    if (!rc)
        rc = compose(&l, &out, &errors, e->header, &file, text.data);
    if (!rc)
        rc = change_set(plan, e->header, out.data);
done:
    free_include_list(&l);
    free(new.data);
    free(before.data);
    free(file.data);
    free(text.data);
    free(out.data);
    free(errors.data);
    return rc;
}
