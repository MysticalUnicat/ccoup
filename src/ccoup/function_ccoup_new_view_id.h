// ccoup
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include "function_ccoup_find_view.h"
#include "function_ccoup_text_hash.h"
/* An id that no kept view has. It is unlikely to have been used before
 * mounting, either. */
static void ccoup_new_view_id(char id[9]) {
  static uint32_t last;
  if (!last) {
    last = (uint32_t)ccoup_text_hash((char *)&(struct {
                                       time_t t;
                                       pid_t p;
                                     }){time(NULL), getpid()},
                                     sizeof(time_t) + sizeof(pid_t));
  }
  do {
    last = last * 1664525 + 1013904223;
    snprintf(id, 9, "%08x", (unsigned)last);
  } while (ccoup_find_view(id));
}
