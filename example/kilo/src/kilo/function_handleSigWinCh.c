// ccoup
#include "kilo/function_handleSigWinCh.h"
#include "kilo/function_editorRefreshScreen.h"
#include "kilo/function_updateWindowSize.h"
#include "kilo/global_E.h"
void handleSigWinCh(int unused) {
    (void)unused;
    updateWindowSize();
    if (E.cy > E.screenrows) E.cy = E.screenrows - 1;
    if (E.cx > E.screencols) E.cx = E.screencols - 1;
    editorRefreshScreen();
}
