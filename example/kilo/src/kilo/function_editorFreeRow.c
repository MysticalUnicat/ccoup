// ccoup
#include "kilo/function_editorFreeRow.h"
#include <stdlib.h>
#include "kilo/typedef_erow.h"
/* Free row's heap allocated stuff. */
void editorFreeRow(erow *row) {
    free(row->render);
    free(row->chars);
    free(row->hl);
}
