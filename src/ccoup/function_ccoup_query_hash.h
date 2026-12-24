// ccoup
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "function_ccoup_text_hash.h"
/* What the first line of a view that was printed without a mount ends with. */
static void ccoup_query_hash(char hash[9], const char *query) {
  snprintf(hash, 9, "%08x", (unsigned)(uint32_t)ccoup_text_hash(query, strlen(query)));
}
