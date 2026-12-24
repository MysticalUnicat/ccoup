// ccoup
#include "kilo/function_editorRowDelChar.h"
#include <string.h>
#include "kilo/function_editorUpdateRow.h"
#include "kilo/global_E.h"
#include "kilo/typedef_erow.h"
/* Delete the character at offset 'at' from the specified row. */
void editorRowDelChar(erow *row, int at) {
    if (row->size <= at) return;
    memmove(row->chars+at,row->chars+at+1,row->size-at);
    editorUpdateRow(row);
    row->size--;
    E.dirty++;
}
