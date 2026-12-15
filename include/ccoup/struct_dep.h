// ccoup
#pragma once
#include <sys/stat.h>
struct dep { /* a file that was read, and how it looked then */
    char *path;
    struct stat st;
};
