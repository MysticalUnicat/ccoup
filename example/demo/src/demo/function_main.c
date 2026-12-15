// ccoup
#include <stdio.h>
#include "demo/function_vec_push.h"
#include "demo/function_say_hello.h"
#include "demo/global_vec_pushes.h"
int main(void)
{
    struct vec v = {0};
    for (int i = 0; i < 10; i++)
        vec_push(&v, i);
    say_hello();
    printf("len=%zu pushes=%d\n", v.len, vec_pushes);
    return 0;
}
