// ccoup
#include "ccoup/global_ccoup_query_lock.h"
#include <pthread.h>
/* Held while views are made or saved. */
pthread_mutex_t ccoup_query_lock = PTHREAD_MUTEX_INITIALIZER;
