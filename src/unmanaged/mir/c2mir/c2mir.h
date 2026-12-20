/* This file is a part of MIR project.
   Copyright (C) 2020-2024 Vladimir Makarov <vmakarov.gcc@gmail.com>.
*/

#ifndef C2MIR_H

#define C2MIR_H

#include "../mir.h"

#define COMMAND_LINE_SOURCE_NAME "<command-line>"
#define STDIN_SOURCE_NAME "<stdin>"

struct c2mir_macro_command {
  int def_p;              /* #define or #undef */
  const char *name, *def; /* def is used only when def_p is true */
};

struct c2m_output {
  FILE *file;
  void (*callback)(void * user_data, const char * text, size_t length);
  void * callback_user_data;
};

typedef struct c2m_output *c2m_output_t;

struct c2m_input {
  int (*getc)(void * user_data);
  void (*close)(void * user_data);
  void * user_data;
};

/* A file-scope declaration, reported while parsing. */
enum c2mir_decl_kind {
  C2MIR_DECL_STRUCT,
  C2MIR_DECL_UNION,
  C2MIR_DECL_ENUM,
  C2MIR_DECL_TYPEDEF,
  C2MIR_DECL_GLOBAL,
  C2MIR_DECL_FUNCTION,
  C2MIR_DECL_ENUMERATOR, /* reported after its enum */
};

struct c2mir_decl {
  enum c2mir_decl_kind kind;
  const char *name;          /* NULL for an unnamed struct, union or enum */
  const char *fname;         /* file the declaration starts in */
  int first_line, last_line; /* of the whole declaration, without comments */
  int definition_p;          /* 0 for a forward declaration */
  int static_p;
};

/* A use of a name declared at file scope, or of a macro. */
enum c2mir_ref_kind {
  C2MIR_REF_STRUCT,
  C2MIR_REF_UNION,
  C2MIR_REF_ENUM,
  C2MIR_REF_ENUMERATOR,
  C2MIR_REF_TYPEDEF,
  C2MIR_REF_GLOBAL,
  C2MIR_REF_FUNCTION,
  C2MIR_REF_MACRO,
  C2MIR_REF_UNKNOWN, /* not declared */
};

struct c2mir_ref {
  enum c2mir_ref_kind kind;
  const char *name;
  const char *tag;                /* the enum of an enumerator, NULL if unnamed; NAME
                                     for an unknown struct, union or enum */
  const char *fname; int line;    /* of the use; of the macro call if a macro made it */
  const char *def_fname; int def_line; /* of the declaration; NULL if unknown */
};

/* A use of a name that the source file itself does not declare. */
enum c2mir_free_kind {
  C2MIR_FREE_CALL, /* name (...) */
  C2MIR_FREE_NAME, /* in other expressions */
  C2MIR_FREE_TYPEDEF,
  C2MIR_FREE_STRUCT,
  C2MIR_FREE_UNION,
  C2MIR_FREE_ENUM,
};

struct c2mir_options {
  c2m_output_t message_output;
  int debug_p, verbose_p, ignore_warnings_p, no_prepro_p, prepro_only_p;
  int syntax_only_p, pedantic_p, asm_p, object_p;
  size_t module_num;
  c2m_output_t prepro_output;
  const char *output_file_name;
  size_t macro_commands_num, include_dirs_num;
  struct c2mir_macro_command *macro_commands;
  const char **include_dirs;
  size_t string_headers_num;
  const char **string_headers_name;
  const char **string_headers_content;
  int (* progmatic_header)(void *user_data, const char *name, struct c2m_input *input);
  void * progmatic_header_user_data;
  void (* deplist)(void * user_data, const char *fname);
  void * deplist_user_data;
  /* called for each file that is looked for or included: gives the text to take
     for it, or sets deleted_p if it is to be missing; otherwise returns NULL */
  const char *(* file_text)(void * user_data, const char *fname, int *deleted_p);
  void * file_text_user_data;
  /* called for each file-scope declaration, in included files too; strings
     are valid only during the call */
  void (* declaration)(void * user_data, const struct c2mir_decl *decl);
  void * declaration_user_data;
  /* called for each use of a name, in included files too; needs syntax_only_p
     to be 0, except for macros */
  void (* reference)(void * user_data, const struct c2mir_ref *ref);
  void * reference_user_data;
  /* called after parsing for uses of names that the source file does not
     declare, even if an included one does; no checking is needed */
  void (* free_name)(void * user_data, enum c2mir_free_kind kind, const char *name);
  void * free_name_user_data;
  /* asked whether an undeclared name should be parsed as a typedef name */
  int (* typedef_name_p)(void * user_data, const char *name);
  void * typedef_name_user_data;
  int check_only_p; /* check the code but generate no MIR */
};

void c2mir_init (MIR_context_t ctx);
void c2mir_finish (MIR_context_t ctx);
int c2mir_compile (MIR_context_t ctx, struct c2mir_options *ops, int (*getc_func) (void *),
                   void *getc_data, const char *source_name, c2m_output_t output);

#endif
