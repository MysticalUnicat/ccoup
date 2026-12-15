// ccoup
#pragma once
/* Called with a name that the file uses but does not declare. type is call (a
 * function being called), name (in other expressions), typedef, struct, union,
 * enum or macro. */
typedef void ccoup_free_name_fn(void *arg, const char *type, const char *name);
