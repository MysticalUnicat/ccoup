// ccoup
#pragma once
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_parsed_decl.h"
static void ccoup_print_decl(void *arg, const struct ccoup_parsed_decl *d)
{
    (void)arg;
    if (strcmp(d->type, "enumerator") == 0)
        return; /* part of its enum */
    printf("%s %s %d-%d %s%s\n", d->type, d->name ? d->name : "(unnamed)",
           d->first_line, d->last_line,
           d->is_definition ? "definition" : "forward",
           d->is_static ? " static" : "");
}
