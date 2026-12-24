// ccoup
#include "kilo/function_editorAtExit.h"
#include <unistd.h>
#include "kilo/function_disableRawMode.h"
/* Called at exit to avoid remaining in raw mode. */
void editorAtExit(void) {
    disableRawMode(STDIN_FILENO);
}
