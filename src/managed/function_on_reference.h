// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ref_type_names.h"
#include "ccoup/struct_parsed_ref.h"
#include "ccoup/struct_request.h"
#include "../unmanaged/mir/c2mir/c2mir.h"
#include "function_has_word.h"
static void on_reference(void *arg, const struct c2mir_ref *ref)
{
    struct request *r = arg;
    /* What a macro expands to counts as used where the macro is, but only
     * names written in the file are its own business. */
    if (!r->options->ref_everywhere &&
        (strcmp(ref->fname, r->path) != 0 || !has_word(r->text, ref->name)))
        return;
    /* Nothing has to be included for -D options, which are in "<command-line>". */
    if (r->options->free_name && ref->kind == C2MIR_REF_MACRO &&
        ref->def_fname && ref->def_fname[0] != '<')
        r->options->free_name(r->options->arg, "macro", ref->name);
    if (!r->options->ref)
        return;
    struct parsed_ref out = {
        .type = ref_type_names[ref->kind],
        .name = ref->tag ? ref->tag : ref->name,
        .path = ref->def_fname,
        .is_tag = ref->kind == C2MIR_REF_UNKNOWN && ref->tag != NULL,
        .line = ref->line,
    };
    r->options->ref(r->options->arg, &out);
}
