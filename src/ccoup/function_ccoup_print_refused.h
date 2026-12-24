// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* Print why a save would be refused, as the report of a check has it: "refused " before each
 * line. */
static void ccoup_print_refused(const char *reason) {
  for (const char *s = reason; *s; s += *s == '\n') {
    size_t n = strcspn(s, "\n");
    printf("refused %.*s\n", (int)n, s);
    s += n;
  }
}
