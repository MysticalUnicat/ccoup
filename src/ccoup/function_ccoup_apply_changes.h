// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "ccoup/global_ccoup_last_change.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_write_temp.h"
/* Make the planned changes. All new texts are written before the first file is
 * replaced, so a full disk does no harm. */
static int ccoup_apply_changes(const struct ccoup_change_list *plan)
{
    char temp[PATH_MAX];
    int rc = 0;
    size_t n = 0;
    for (; !rc && n < plan->n; n++) {
        const struct ccoup_change *c = &plan->v[n];
        snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
        if (c->text)
            rc = ccoup_write_temp(temp, c->path, c->text);
    }
    for (size_t i = 0; i < n; i++) {
        const struct ccoup_change *c = &plan->v[i];
        snprintf(temp, sizeof temp, "%s.ccoup-new", c->path);
        if (c->text &&
            (rc || renameat(ccoup_root_fd, temp, ccoup_root_fd, c->path) != 0)) {
            if (!rc)
                rc = -errno;
            unlinkat(ccoup_root_fd, temp, 0);
        }
    }
    for (size_t i = 0; !rc && i < plan->n; i++)
        if (!plan->v[i].text && unlinkat(ccoup_root_fd, plan->v[i].path, 0) != 0 &&
            errno != ENOENT)
            rc = -errno;
    clock_gettime(CLOCK_REALTIME, &ccoup_last_change);
    return rc;
}
