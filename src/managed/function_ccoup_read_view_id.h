// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
/* Read the first line of a saved view. */
static int ccoup_read_view_id(const struct ccoup_buf *text, char id[9],
                              char query[NAME_MAX + 1])
{
    char line[NAME_MAX + 64];
    int start = 0;
    snprintf(line, sizeof line, "%.*s", (int)strcspn(text->data, "\n"), text->data);
    query[0] = '\0';
    if (sscanf(line, "// ccoup view %8[0-9a-f]: %n", id, &start) != 1 || !start)
        return 0;
    char *end = strstr(line + start, " (");
    if (end)
        *end = '\0';
    if (strlen(line + start) > NAME_MAX)
        return 0;
    strcpy(query, line + start);
    return *query != '\0';
}
