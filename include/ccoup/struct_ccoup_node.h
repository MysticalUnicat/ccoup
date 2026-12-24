// ccoup
#pragma once
/* A declaration that a view may show. */
struct ccoup_node {
  char *path;        /* relative to the project */
  char *module;      /* NULL if unmanaged */
  char *type, *name; /* NULL for an unmanaged file that has errors */
  int ns;            /* if managed, index into namespaces, else -1 */
  int where;         /* 0 in include/, 1 .h in src/, 2 .c in src/ */
  int first, last;   /* lines, if unmanaged */
  int is_static;     /* if unmanaged */
  int is_target;     /* what the query is about */
  int is_use;        /* used by a target in another block */
  int is_user;       /* uses a target in another block */
  int is_picked;     /* to be shown */
};
