// ccoup
#pragma once
/* A name declared by a header that is not found by its file name alone. */
struct symbol {
    char *type; /* as in struct parsed_decl */
    char *name;
    char *include; /* what to write after #include to get it, with quotes;
                    * NULL for a declaration in the file itself */
    int is_definition;
    int is_static;
};
