// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdio.h>
#include <unistd.h>
/* Whether a request to the mount comes from this program: from looking for a header at a path
 * that leads there. That may be done with ccoup_query_lock held, so views would block it. */
static int ccoup_is_own_request(void) {
  char thread[64];
  snprintf(thread, sizeof thread, "/proc/self/task/%d", (int)fuse_get_context()->pid);
  return access(thread, F_OK) == 0;
}
