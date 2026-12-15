// ccoup
#pragma once
/* Names a system header is the right one to include for, separated by spaces. */
struct ccoup_system_header {
    const char *path;
    const char *typedefs;
    const char *names; /* everything else: functions, macros, struct tags... */
};
