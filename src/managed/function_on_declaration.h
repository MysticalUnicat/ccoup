// ccoup
#pragma once
#include <string.h>
#include "ccoup/global_type_names.h"
#include "ccoup/struct_parsed_decl.h"
#include "ccoup/struct_request.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
static void on_declaration(void *arg, const struct c2mir_decl *d)
{
    struct request *r = arg;
    if (strcmp(d->fname, r->path) != 0)
        return; /* from an included file */
    struct parsed_decl out = {
        .type = type_names[d->kind],
        .name = d->name,
        .first_line = d->first_line,
        .last_line = d->last_line,
        .is_definition = d->definition_p,
        .is_static = d->static_p,
    };
    r->options->decl(r->options->arg, &out);
}
