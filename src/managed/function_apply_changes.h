// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "function_write_temp.h"
/* Make the planned changes. All new texts are written before the first file is
 * replaced, so a full disk does no harm. */
static int apply_changes(const struct change_list *plan)
{
    char temp[PATH_MAX];
    int rc = 0;
    size_t n = 0;
    for (; !rc && n < plan->n; n++) {
        const struct change *c = &plan->v[n];
        snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
        if (c->text)
            rc = write_temp(temp, c->path, c->text);
    }
    for (size_t i = 0; i < n; i++) {
        const struct change *c = &plan->v[i];
        snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
        if (c->text && (rc || renameat(root_fd, temp, root_fd, c->path) != 0)) {
            if (!rc)
                rc = -errno;
            unlinkat(root_fd, temp, 0);
        }
    }
    for (size_t i = 0; !rc && i < plan->n; i++)
        if (!plan->v[i].text && unlinkat(root_fd, plan->v[i].path, 0) != 0 &&
            errno != ENOENT)
            rc = -errno;
    return rc;
}
