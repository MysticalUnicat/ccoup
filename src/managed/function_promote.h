// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_path.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_node.h"
#include "function_apply_changes.h"
#include "function_buf_printf.h"
#include "function_can_promote.h"
#include "function_file_present.h"
#include "function_free_change_list.h"
#include "function_plan_promotion.h"
#include "function_try_changes.h"
/* Make an unmanaged declaration a managed one, and print the files that changed. */
static int promote(struct graph *g, const char *type, const char *name)
{
    struct change_list plan = {0};
    struct buf why = {0};
    const struct node *x = NULL;
    for (size_t i = 0; i < g->n && !x; i++)
        if (g->v[i].ns < 0 && g->v[i].name && !strcmp(g->v[i].name, name) &&
            !strcmp(g->v[i].type, type) && strcmp(type, "enumerator") != 0)
            x = &g->v[i];
    int rc = x ? 0 : -EINVAL;
    if (!x)
        buf_printf(&why, "src/unmanaged/ does not define it");
    else if (!can_promote(g, x, &why))
        rc = g->rc ? g->rc : -EINVAL;
    if (!rc)
        rc = plan_promotion(x, &plan, &why);
    if (!rc)
        rc = try_changes(&plan, name, &why);
    int *is_old = calloc(plan.n + 1, sizeof *is_old);
    if (!is_old)
        rc = -ENOMEM;
    for (size_t i = 0; !rc && i < plan.n; i++)
        is_old[i] = file_present(project_path, NULL, plan.v[i].path);
    if (!rc)
        rc = apply_changes(&plan);
    for (size_t i = 0; !rc && i < plan.n; i++)
        if (plan.v[i].text || is_old[i])
            printf("%s %s\n", !plan.v[i].text ? "deleted" : is_old[i] ? "changed" : "new",
                   plan.v[i].path);
    if (rc)
        fprintf(stderr, "cannot promote %s %s: %s%s", type, name,
                why.len ? why.data : strerror(-rc),
                why.len && why.data[why.len - 1] == '\n' ? "" : "\n");
    free(is_old);
    free(why.data);
    free_change_list(&plan);
    return rc ? 1 : 0;
}
