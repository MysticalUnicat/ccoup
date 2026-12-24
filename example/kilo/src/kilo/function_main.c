// ccoup
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "kilo/function_editorOpen.h"
#include "kilo/function_editorProcessKeypress.h"
#include "kilo/function_editorRefreshScreen.h"
#include "kilo/function_editorSelectSyntaxHighlight.h"
#include "kilo/function_editorSetStatusMessage.h"
#include "kilo/function_enableRawMode.h"
#include "kilo/function_initEditor.h"
int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr,"Usage: kilo <filename>\n");
        exit(1);
    }

    initEditor();
    editorSelectSyntaxHighlight(argv[1]);
    editorOpen(argv[1]);
    enableRawMode(STDIN_FILENO);
    editorSetStatusMessage(
        "HELP: Ctrl-S = save | Ctrl-Q = quit | Ctrl-F = find");
    while(1) {
        editorRefreshScreen();
        editorProcessKeypress(STDIN_FILENO);
    }
    return 0;
}
