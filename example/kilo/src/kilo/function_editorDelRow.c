// ccoup
#include "kilo/function_editorDelRow.h"
#include <string.h>
#include "kilo/function_editorFreeRow.h"
#include "kilo/global_E.h"
#include "kilo/typedef_erow.h"
/* Remove the row at the specified position, shifting the remainign on the
 * top. */
void editorDelRow(int at) {
    erow *row;

    if (at >= E.numrows) return;
    row = E.row+at;
    editorFreeRow(row);
    memmove(E.row+at,E.row+at+1,sizeof(E.row[0])*(E.numrows-at-1));
    for (int j = at; j < E.numrows-1; j++) E.row[j].idx++;
    E.numrows--;
    E.dirty++;
}
