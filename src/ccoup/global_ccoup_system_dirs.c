// ccoup
#include "ccoup/global_ccoup_system_dirs.h"
#include <stddef.h>
/* Where MIR finds system headers, longest first. */
const char *const ccoup_system_dirs[] = {
  "/usr/include/x86_64-linux-gnu",
  "/usr/include/aarch64-linux-gnu",
  "/usr/include/riscv64-linux-gnu",
  "/usr/include/s390x-linux-gnu",
  "/usr/include/powerpc64le-linux-gnu",
  "/usr/include/powerpc64-linux-gnu",
  "/usr/local/include",
  "/usr/include",
  NULL,
};
