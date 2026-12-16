// ccoup
#pragma once
#include <stdio.h>
#include <sys/stat.h>
/* What has to be the same for a cache to make sense: its tables, and the program
 * that filled it. */
static void ccoup_db_version(char out[64]) {
  struct stat st = {0};
  stat("/proc/self/exe", &st);
  snprintf(out, 64, "1 %lld.%09ld %lld", (long long)st.st_mtim.tv_sec, st.st_mtim.tv_nsec, (long long)st.st_size);
}
