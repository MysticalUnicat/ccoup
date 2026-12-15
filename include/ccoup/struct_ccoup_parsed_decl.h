// ccoup
#pragma once
/* One file-scope declaration. `int a, b;` gives two. */
struct ccoup_parsed_decl {
  const char *type;          /* struct, union, enum, typedef, global, function
                              * or enumerator */
  const char *name;          /* NULL for an unnamed struct, union or enum */
  int first_line, last_line; /* whole declaration, leading comment excluded */
  int is_definition;         /* 0 for a forward declaration */
  int is_static;
};
