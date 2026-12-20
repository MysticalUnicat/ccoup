// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include "ccoup/enum_ccoup_db_mode.h"
#include "ccoup/global_ccoup_db.h"
#include "ccoup/global_ccoup_fill_thread.h"
#include "ccoup/global_ccoup_is_filling.h"
#include "function_ccoup_fill_cache.h"
#include "function_ccoup_open_db.h"
static void *ccoup_fuse_init(struct fuse_conn_info *conn, struct fuse_config *cfg) {
  /* Else the kernel lets nobody look in a directory while someone there waits for a view, not
   * even the one who makes that, for a header. */
  conn->want |= conn->capable & FUSE_CAP_PARALLEL_DIROPS;
  cfg->use_ino = 0;
  cfg->kernel_cache = 0;
  cfg->attr_timeout = 0; /* query output changes with the tree */
  cfg->entry_timeout = 0;
  cfg->negative_timeout = 0;
  /* Not before: these do not survive going to the background. */
  ccoup_open_db(CCOUP_DB_MOUNT);
  if (ccoup_db) {
    sigset_t all, old;
    sigfillset(&all);
    pthread_sigmask(SIG_SETMASK, &all, &old); /* signals are for FUSE */
    ccoup_is_filling = 1;
    if (pthread_create(&ccoup_fill_thread, NULL, ccoup_fill_cache, NULL) != 0) {
      ccoup_is_filling = 0;
    }
    pthread_sigmask(SIG_SETMASK, &old, NULL);
  }
  return NULL;
}
