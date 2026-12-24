// ccoup
#include "kilo/function_disableRawMode.h"
#include <termios.h>
#include "kilo/global_E.h"
#include "kilo/global_orig_termios.h"
void disableRawMode(int fd) {
    /* Don't even check the return value as it's too late. */
    if (E.rawmode) {
        tcsetattr(fd,TCSAFLUSH,&orig_termios);
        E.rawmode = 0;
    }
}
