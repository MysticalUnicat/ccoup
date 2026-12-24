// ccoup
#include "kilo/function_initEditor.h"
#include <signal.h>
#include <stddef.h>
#include "kilo/function_handleSigWinCh.h"
#include "kilo/function_updateWindowSize.h"
#include "kilo/global_E.h"
void initEditor(void) {
    E.cx = 0;
    E.cy = 0;
    E.rowoff = 0;
    E.coloff = 0;
    E.numrows = 0;
    E.row = NULL;
    E.dirty = 0;
    E.filename = NULL;
    E.syntax = NULL;
    updateWindowSize();
    signal(SIGWINCH, handleSigWinCh);
}
