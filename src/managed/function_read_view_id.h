// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_buf.h"
/* Read the first line of a saved view. */
static int read_view_id(const struct buf *text, char id[9], char prefix[NAME_MAX + 1])
{
    char line[NAME_MAX + 64];
    int end = 0;
    snprintf(line, sizeof line, "%.*s", (int)strcspn(text->data, "\n"), text->data);
    prefix[0] = '\0';
    return sscanf(line, "// ccoup view %8[0-9a-f]: prefix %255s%n", id, prefix, &end) == 2 &&
           end;
}
