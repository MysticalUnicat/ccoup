// ccoup
#include "kilo/function_abFree.h"
#include <stdlib.h>
#include "kilo/struct_abuf.h"
void abFree(struct abuf *ab) {
    free(ab->b);
}
