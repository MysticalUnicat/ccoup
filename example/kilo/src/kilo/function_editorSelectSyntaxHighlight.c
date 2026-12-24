// ccoup
#include "kilo/function_editorSelectSyntaxHighlight.h"
#include <stddef.h>
#include <string.h>
#include "kilo/global_E.h"
#include "kilo/global_HLDB.h"
#include "kilo/struct_editorSyntax.h"
/* Select the syntax highlight scheme depending on the filename,
 * setting it in the global state E.syntax. */
void editorSelectSyntaxHighlight(char *filename) {
    for (unsigned int j = 0; j < sizeof(HLDB)/sizeof(HLDB[0]); j++) {
        struct editorSyntax *s = HLDB+j;
        unsigned int i = 0;
        while(s->filematch[i]) {
            char *p;
            int patlen = strlen(s->filematch[i]);
            if ((p = strstr(filename,s->filematch[i])) != NULL) {
                if (s->filematch[i][0] != '.' || p[patlen] == '\0') {
                    E.syntax = s;
                    return;
                }
            }
            i++;
        }
    }
}
