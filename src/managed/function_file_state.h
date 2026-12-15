// ccoup
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "function_append_decl_text.h"
#include "function_is_unmanaged_path.h"
#include "function_read_file.h"
#include "function_text_hash.h"
/* A number that changes when the part of a file that views depend on does: all
 * of an unmanaged file, but not the include lines of a managed one. */
static uint64_t file_state(const char *path)
{
    struct buf text = {0}, shown = {0};
    uint64_t state = 0; /* missing */
    if (read_file(&text, root_fd, path) == 0) {
        if (is_unmanaged_path(path))
            state = text_hash(text.data, text.len);
        else if (append_decl_text(&shown, text.data, text.len) == 0)
            state = text_hash(shown.data, shown.len);
    }
    free(text.data);
    free(shown.data);
    return state;
}
