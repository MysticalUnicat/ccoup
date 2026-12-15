// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_check_file.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_link_tree.h"
#include "function_ccoup_list_managed.h"
#include "function_ccoup_list_unmanaged.h"
#include "function_ccoup_new_errors.h"
#include "function_ccoup_read_file.h"
#include "function_ccoup_remove_one.h"
#include "function_ccoup_tidy_errors.h"
/* Make the planned changes to a copy of the project, and see if that breaks any
 * unmanaged file, or any managed one that mentions name. Says what is wrong. */
static int ccoup_try_changes(const struct ccoup_change_list *plan, const char *name,
                             struct ccoup_buf *why)
{
    const char *tmp = getenv("TMPDIR");
    char dir[PATH_MAX], from[PATH_MAX], to[PATH_MAX + 16];
    snprintf(dir, sizeof dir, "%s/ccoup-XXXXXX", tmp && *tmp ? tmp : "/tmp");
    if (!mkdtemp(dir))
        return -errno;
    int rc = 0;
    for (int i = 0; !rc && i < 2; i++) {
        snprintf(from, sizeof from, "%s/%s", ccoup_project_path, i ? "include" : "src");
        snprintf(to, sizeof to, "%s/%s", dir, i ? "include" : "src");
        if (access(from, F_OK) == 0)
            rc = ccoup_link_tree(from, to, 1);
    }
    /* Links are replaced by new files, so this leaves the project alone. */
    int copy_fd = rc ? -1 : open(dir, O_RDONLY | O_DIRECTORY), project_fd = ccoup_root_fd;
    if (!rc && copy_fd < 0)
        rc = -errno;
    if (!rc) {
        ccoup_root_fd = copy_fd;
        rc = ccoup_apply_changes(plan);
        ccoup_root_fd = project_fd;
    }
    if (copy_fd >= 0)
        close(copy_fd);

    char **files = NULL;
    size_t n = 0, cap = 0;
    if (!rc)
        rc = ccoup_list_unmanaged("src/unmanaged", &files, &n, &cap);
    size_t n_unmanaged = n;
    if (!rc)
        rc = ccoup_list_managed(&files, &n, &cap);
    for (size_t i = 0; !rc && i < plan->n; i++)
        if (plan->v[i].text && !ccoup_add_string(&files, &n, &cap, plan->v[i].path))
            rc = -ENOMEM;
    for (size_t i = 0; !rc && i < n; i++) {
        struct ccoup_buf text = {0}, errors = {0}, before = {0}, new = {0};
        const struct ccoup_change *c = ccoup_change_find(plan, files[i]);
        if (i >= n_unmanaged && !c)
            rc = ccoup_read_file(&text, ccoup_root_fd, files[i]);
        if (!rc && !(c && !c->text) &&
            (c || i < n_unmanaged || (text.len && ccoup_has_word(text.data, name)))) {
            rc = ccoup_check_file(dir, files[i], &errors);
            if (rc == 1 && ccoup_file_present(ccoup_project_path, NULL, files[i]))
                ccoup_check_file(ccoup_project_path, files[i], &before);
            /* Errors that were there before do not matter. */
            if (rc == 1)
                rc = ccoup_new_errors(&new, before.data, errors.data);
            if (!rc && new.len) {
                ccoup_buf_printf(why, "that would break %s:\n", files[i]);
                ccoup_tidy_errors(why, new.data, files[i]);
                rc = -EINVAL;
            }
        }
        free(text.data);
        free(errors.data);
        free(before.data);
        free(new.data);
    }
    ccoup_free_strings(files, n);
    nftw(dir, ccoup_remove_one, 16, FTW_DEPTH | FTW_PHYS);
    return rc;
}
