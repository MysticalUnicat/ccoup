// ccoup
#include "kilo/function_updateWindowSize.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "kilo/function_getWindowSize.h"
#include "kilo/global_E.h"
void updateWindowSize(void) {
    if (getWindowSize(STDIN_FILENO,STDOUT_FILENO,
                      &E.screenrows,&E.screencols) == -1) {
        perror("Unable to query the screen for size (columns / rows)");
        exit(1);
    }
    E.screenrows -= 2; /* Get room for status bar. */
}
