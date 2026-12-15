// ccoup
#include "ccoup/global_decl_cache_lock.h"
#include <pthread.h>
pthread_mutex_t decl_cache_lock = PTHREAD_MUTEX_INITIALIZER;
