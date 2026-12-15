// ccoup
#include "ccoup/global_ccoup_decl_cache_lock.h"
#include <pthread.h>
pthread_mutex_t ccoup_decl_cache_lock = PTHREAD_MUTEX_INITIALIZER;
