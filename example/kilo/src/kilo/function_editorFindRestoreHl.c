// ccoup
#include "kilo/function_editorFindRestoreHl.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "kilo/global_E.h"
/* Undo the highlighting of a match in the row 'line', if there is any, and free
 * the saved one. */
void editorFindRestoreHl(char **saved_hl, int line) {
    if (*saved_hl) {
        memcpy(E.row[line].hl,*saved_hl, E.row[line].rsize);
        free(*saved_hl);
        *saved_hl = NULL;
    }
}
