// ccoup
#pragma once
#include <pthread.h>
#include <stddef.h>
#include "ccoup/global_ccoup_fill_thread.h"
#include "ccoup/global_ccoup_is_filling.h"
#include "ccoup/global_ccoup_query_lock.h"
#include "function_ccoup_close_db.h"
static void ccoup_fuse_destroy(void *data) {
  (void)data;
  pthread_mutex_lock(&ccoup_query_lock);
  int was_filling = ccoup_is_filling;
  ccoup_is_filling = 0;
  pthread_mutex_unlock(&ccoup_query_lock);
  if (was_filling) {
    pthread_join(ccoup_fill_thread, NULL);
  }
  ccoup_close_db();
}
