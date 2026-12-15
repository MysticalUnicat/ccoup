// ccoup
#pragma once
/* A file to write, or to delete if text is NULL. */
struct change {
    char *path; /* relative to the project */
    char *text;
};
