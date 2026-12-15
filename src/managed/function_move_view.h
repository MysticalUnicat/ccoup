// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_edit.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_add_block.h"
#include "function_add_file.h"
#include "function_free_files.h"
#include "function_replace_string.h"
/* Bring a view up to date with edits that were made through it, so that it can
 * be saved again. */
static int move_view(struct view *v, const struct edit *managed, size_t n_managed,
                     const struct edit *unmanaged, size_t n_unmanaged)
{
    int rc = 0;
    for (size_t i = 0; !rc && i < n_unmanaged; i++) {
        struct view_block *b = unmanaged[i].old;
        int lines = 0;
        for (const char *s = unmanaged[i].text; (s = strchr(s, '\n')); s++)
            lines++;
        int by = lines - (b->last - b->first + 1);
        for (size_t j = 0; j < v->n_blocks; j++) {
            struct view_block *o = &v->blocks[j];
            if (!o->name && o->first > b->last && strcmp(o->path, b->path) == 0) {
                o->first += by;
                o->last += by;
            }
        }
        b->last += by;
        rc = replace_string(&b->text, unmanaged[i].text);
    }
    for (size_t i = 0; !rc && i < n_managed; i++) {
        const struct edit *e = &managed[i];
        struct view_block *b = e->old;
        if (!b)
            continue;
        if (!(rc = replace_string(&b->text, e->text)) &&
            !(rc = replace_string(&b->type, e->type)) &&
            !(rc = replace_string(&b->name, e->name)))
            rc = replace_string(&b->path, e->path);
    }
    /* Last, because adding moves the blocks that e->old points to. */
    for (size_t i = 0; !rc && i < n_managed; i++)
        if (!managed[i].old)
            rc = add_block(v, &(struct view_block){
                .marker = (char *)managed[i].marker, .text = (char *)managed[i].text,
                .type = (char *)managed[i].type, .name = (char *)managed[i].name,
                .path = (char *)managed[i].path,
            });
    free_files(v);
    for (size_t i = 0; !rc && i < v->n_blocks; i++)
        rc = add_file(v, v->blocks[i].path);
    return rc;
}
