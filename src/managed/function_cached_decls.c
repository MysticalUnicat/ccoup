// ccoup
#include "ccoup/function_cached_decls.h"
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/global_decl_cache.h"
#include "ccoup/global_decl_cache_lock.h"
#include "ccoup/global_n_project_defines.h"
#include "ccoup/global_project_defines.h"
#include "ccoup/struct_entry.h"
#include "ccoup/struct_parse_options.h"
#include "ccoup/typedef_parsed_decl_fn.h"
#include "function_add_decl.h"
#include "function_add_dep.h"
#include "function_clear.h"
#include "function_is_current.h"
int cached_decls(const char *project, const char *file, parsed_decl_fn *fn,
                 void *arg)
{
    int rc;
    pthread_mutex_lock(&decl_cache_lock);
    struct entry *e = decl_cache;
    while (e && strcmp(e->file, file) != 0)
        e = e->next;
    if (!e) {
        e = calloc(1, sizeof *e);
        if (!e || !(e->file = strdup(file))) {
            free(e);
            pthread_mutex_unlock(&decl_cache_lock);
            return -ENOMEM;
        }
        e->next = decl_cache;
        decl_cache = e;
    }
    if (!is_current(e)) {
        clear(e);
        clock_gettime(CLOCK_REALTIME, &e->parsed);
        struct parse_options options = {
            .decl = add_decl, .dep = add_dep, .arg = e, .quiet = 1,
            .defines = project_defines, .n_defines = n_project_defines,
        };
        e->result = parse_file(project, file, &options);
    }
    rc = e->result;
    if (e->out_of_memory) {
        clear(e);
        rc = -ENOMEM;
    }
    for (size_t i = 0; i < e->n_decls; i++)
        fn(arg, &e->decls[i]);
    pthread_mutex_unlock(&decl_cache_lock);
    return rc;
}
