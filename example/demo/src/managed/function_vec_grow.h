// ccoup
#pragma once
#include <stdlib.h>
#include "demo/struct_vec.h"
static void vec_grow(struct vec *v)
{
    v->cap = v->cap ? v->cap * 2 : 4;
    v->data = realloc(v->data, v->cap * sizeof *v->data);
}
