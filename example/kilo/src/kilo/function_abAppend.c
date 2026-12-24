// ccoup
#include "kilo/function_abAppend.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "kilo/struct_abuf.h"
void abAppend(struct abuf *ab, const char *s, int len) {
    char *new = realloc(ab->b,ab->len+len);

    if (new == NULL) return;
    memcpy(new+ab->len,s,len);
    ab->b = new;
    ab->len += len;
}
