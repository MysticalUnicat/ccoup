// ccoup
#pragma once
#include <stdlib.h>
#include "ccoup/struct_view.h"
#include "function_free_blocks.h"
#include "function_free_files.h"
static void free_view(struct view *v)
{
    if (!v)
        return;
    free_blocks(v);
    free_files(v);
    free(v->prefix);
    free(v->text.data);
    free(v->failed);
    free(v->reason);
    free(v);
}
