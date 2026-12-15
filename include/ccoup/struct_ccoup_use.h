// ccoup
#pragma once
/* A use of a declaration that a file does not make itself, or that is in the
 * same unmanaged file. */
struct ccoup_use {
    const char *type; /* as passed to a ccoup_free_name_fn if path is NULL, else as in
                       * struct ccoup_parsed_ref */
    char *name;
    char *path; /* file that declares it, relative to the project; "" if outside */
    int line;   /* of the use; 0 for managed files */
};
