/* Understanding C source, through MIR's C front end (third_party/mir). */
#ifndef CCOUP_PARSE_H
#define CCOUP_PARSE_H

/* One file-scope declaration. `int a, b;` gives two. */
struct parsed_decl {
    const char *type; /* struct, union, enum, typedef, global or function */
    const char *name; /* NULL for an unnamed struct, union or enum */
    int first_line, last_line; /* whole declaration, leading comment excluded */
    int is_definition;         /* 0 for a forward declaration */
    int is_static;
};

typedef void parsed_decl_fn(void *arg, const struct parsed_decl *d);

/* Parse a file, given relative to the project directory, and call fn for each
 * declaration in the file itself (not in what it includes). Syntax errors are
 * printed to stderr. Returns 0, 1 if there were syntax errors, or -errno. */
int parse_file(const char *project, const char *file, parsed_decl_fn *fn,
               void *arg);

#endif
