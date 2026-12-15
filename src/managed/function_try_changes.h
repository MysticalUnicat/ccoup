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
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "function_add_string.h"
#include "function_apply_changes.h"
#include "function_buf_printf.h"
#include "function_change_find.h"
#include "function_check_file.h"
#include "function_file_present.h"
#include "function_free_strings.h"
#include "function_has_word.h"
#include "function_link_tree.h"
#include "function_list_managed.h"
#include "function_list_unmanaged.h"
#include "function_new_errors.h"
#include "function_read_file.h"
#include "function_remove_one.h"
#include "function_tidy_errors.h"
/* Make the planned changes to a copy of the project, and see if that breaks any
 * unmanaged file, or any managed one that mentions name. Says what is wrong. */
static int try_changes(const struct change_list *plan, const char *name,
                       struct buf *why)
{
    const char *tmp = getenv("TMPDIR");
    char dir[PATH_MAX], from[PATH_MAX], to[PATH_MAX + 16];
    snprintf(dir, sizeof dir, "%s/ccoup-XXXXXX", tmp && *tmp ? tmp : "/tmp");
    if (!mkdtemp(dir))
        return -errno;
    int rc = 0;
    for (int i = 0; !rc && i < 2; i++) {
        snprintf(from, sizeof from, "%s/%s", project_path, i ? "include" : "src");
        snprintf(to, sizeof to, "%s/%s", dir, i ? "include" : "src");
        if (access(from, F_OK) == 0)
            rc = link_tree(from, to, 1);
    }
    /* Links are replaced by new files, so this leaves the project alone. */
    int copy_fd = rc ? -1 : open(dir, O_RDONLY | O_DIRECTORY), project_fd = root_fd;
    if (!rc && copy_fd < 0)
        rc = -errno;
    if (!rc) {
        root_fd = copy_fd;
        rc = apply_changes(plan);
        root_fd = project_fd;
    }
    if (copy_fd >= 0)
        close(copy_fd);

    char **files = NULL;
    size_t n = 0, cap = 0;
    if (!rc)
        rc = list_unmanaged("src/unmanaged", &files, &n, &cap);
    size_t n_unmanaged = n;
    if (!rc)
        rc = list_managed(&files, &n, &cap);
    for (size_t i = 0; !rc && i < plan->n; i++)
        if (plan->v[i].text && !add_string(&files, &n, &cap, plan->v[i].path))
            rc = -ENOMEM;
    for (size_t i = 0; !rc && i < n; i++) {
        struct buf text = {0}, errors = {0}, before = {0}, new = {0};
        const struct change *c = change_find(plan, files[i]);
        if (i >= n_unmanaged && !c)
            rc = read_file(&text, root_fd, files[i]);
        if (!rc && !(c && !c->text) &&
            (c || i < n_unmanaged || (text.len && has_word(text.data, name)))) {
            rc = check_file(dir, files[i], &errors);
            if (rc == 1 && file_present(project_path, NULL, files[i]))
                check_file(project_path, files[i], &before);
            /* Errors that were there before do not matter. */
            if (rc == 1)
                rc = new_errors(&new, before.data, errors.data);
            if (!rc && new.len) {
                buf_printf(why, "that would break %s:\n", files[i]);
                tidy_errors(why, new.data, files[i]);
                rc = -EINVAL;
            }
        }
        free(text.data);
        free(errors.data);
        free(before.data);
        free(new.data);
    }
    free_strings(files, n);
    nftw(dir, remove_one, 16, FTW_DEPTH | FTW_PHYS);
    return rc;
}
