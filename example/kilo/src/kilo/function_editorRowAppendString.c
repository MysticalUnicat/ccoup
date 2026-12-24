// ccoup
#include "kilo/function_editorRowAppendString.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "kilo/function_editorUpdateRow.h"
#include "kilo/global_E.h"
#include "kilo/typedef_erow.h"
/* Append the string 's' at the end of a row */
void editorRowAppendString(erow *row, char *s, size_t len) {
    row->chars = realloc(row->chars,row->size+len+1);
    memcpy(row->chars+row->size,s,len);
    row->size += len;
    row->chars[row->size] = '\0';
    editorUpdateRow(row);
    E.dirty++;
}
