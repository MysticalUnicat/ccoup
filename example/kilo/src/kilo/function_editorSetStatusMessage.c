// ccoup
#include "kilo/function_editorSetStatusMessage.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>
#include "kilo/global_E.h"
/* Set an editor status message for the second line of the status, at the
 * end of the screen. */
void editorSetStatusMessage(const char *fmt, ...) {
    va_list ap;
    va_start(ap,fmt);
    vsnprintf(E.statusmsg,sizeof(E.statusmsg),fmt,ap);
    va_end(ap);
    E.statusmsg_time = time(NULL);
}
