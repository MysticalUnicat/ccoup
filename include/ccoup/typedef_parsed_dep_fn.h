// ccoup
#pragma once
/* Called with the path of each file read: the file itself and its includes. */
typedef void parsed_dep_fn(void *arg, const char *path);
