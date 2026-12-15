// ccoup
#pragma once
#include <stddef.h>
#include <sys/stat.h>
#include <time.h>
#include "ccoup/struct_entry.h"
#include "function_seconds.h"
static int is_current(const struct entry *e)
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    for (size_t i = 0; i < e->n_deps; i++) {
        const struct stat *a = &e->deps[i].st;
        struct stat b;
        if (a->st_ino == 0) { /* a missing header: look again now and then */
            if (seconds(e->parsed, now) > 2 || seconds(e->parsed, now) < 0)
                return 0;
            continue;
        }
        if (stat(e->deps[i].path, &b) != 0 || a->st_ino != b.st_ino ||
            a->st_dev != b.st_dev || a->st_size != b.st_size ||
            seconds(a->st_mtim, b.st_mtim) != 0 ||
            seconds(a->st_ctim, b.st_ctim) != 0)
            return 0;
        /* Timestamps are coarse, so a change just after one this recent
         * could go unseen. */
        if (seconds(a->st_ctim, e->parsed) < 0.05)
            return 0;
    }
    return e->n_deps > 0;
}
