// ccoup
#pragma once
/* A use of something that is not local to a function. */
struct ccoup_parsed_ref {
    const char *type; /* as in struct ccoup_parsed_decl, or macro, or unknown */
    const char *name; /* an unnamed enum goes by the name of the constant */
    const char *path; /* file that declares it, NULL if unknown */
    int is_tag;       /* if unknown: of a struct, union or enum */
    int line;         /* of the use */
};
