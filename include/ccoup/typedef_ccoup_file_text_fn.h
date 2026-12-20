// ccoup
#pragma once
/* Called with the path of each file that is looked for. Returns the text to take for it, or
 * sets is_deleted if it is to be missing. For any other file it returns NULL. */
typedef const char *ccoup_file_text_fn(void *arg, const char *path, int *is_deleted);
