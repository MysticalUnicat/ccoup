// ccoup
#include "demo/function_vec_push.h"
#include "demo/global_vec_pushes.h"
#include "function_vec_grow.h"
void vec_push(struct vec *v, int x)
{
    if (v->len == v->cap)
        vec_grow(v);
    v->data[v->len++] = x;
    vec_pushes++;
}
