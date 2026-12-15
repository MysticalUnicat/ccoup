// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/global_n_project_defines.h"
#include "ccoup/global_project_defines.h"
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/global_use_cache.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_entry.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_parse_options.h"
#include "function_add_dep.h"
#include "function_add_free_use.h"
#include "function_add_include_uses.h"
#include "function_add_ref_use.h"
#include "function_cache_entry.h"
#include "function_clear.h"
#include "function_is_current.h"
#include "function_is_typedef_use.h"
#include "function_is_unmanaged_path.h"
#include "function_names_text.h"
#include "function_read_file.h"
/* What a file uses, or NULL if out of memory. Managed files do not need to have
 * their #include lines, and their names are not looked up yet. */
static const struct entry *cached_uses(struct include_list *l, const char *file)
{
    struct entry *e = cache_entry(&use_cache, file);
    int is_managed = !is_unmanaged_path(file);
    /* If it could not be parsed, some new typedef may have changed that. */
    if (!e || (is_current(e) && !(is_managed && e->result)))
        return e;
    clear(e);
    clock_gettime(CLOCK_REALTIME, &e->parsed);
    e->names = l;
    struct parse_options options = {
        .dep = add_dep, .arg = e, .quiet = 1,
        .defines = project_defines, .n_defines = n_project_defines,
    };
    struct buf text = {0}, stripped = {0};
    int rc = 0;
    if (is_managed) {
        options.free_name = add_free_use;
        options.is_typedef = is_typedef_use;
        rc = read_file(&text, root_fd, file);
        if (!rc)
            rc = names_text(l, &stripped, &text);
        options.text = stripped.data;
    } else {
        options.ref = add_ref_use;
    }
    e->result = rc ? rc : parse_file(project_path, file, &options);
    if (is_managed && e->result && text.len)
        add_include_uses(e, &text);
    free(text.data);
    free(stripped.data);
    if (!e->out_of_memory)
        return e;
    clear(e);
    return NULL;
}
