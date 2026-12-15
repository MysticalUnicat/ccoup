// ccoup
#pragma once
#include <stdio.h>
#include "ccoup/struct_parsed_decl.h"
static void print_decl(void *arg, const struct parsed_decl *d)
{
    (void)arg;
    printf("%s %s %d-%d %s%s\n", d->type, d->name ? d->name : "(unnamed)",
           d->first_line, d->last_line,
           d->is_definition ? "definition" : "forward",
           d->is_static ? " static" : "");
}
