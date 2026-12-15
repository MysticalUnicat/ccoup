// ccoup
#pragma once
/* A declaration that a view may show. */
struct ccoup_node {
    char *path;       /* relative to the project */
    char *type, *name; /* NULL for an unmanaged file that has errors */
    int ns;           /* if managed, index into namespaces, else -1 */
    int where;        /* 0 include/, 1 src/managed *.h, 2 src/managed *.c */
    int first, last;  /* lines, if unmanaged */
    int is_static;    /* if unmanaged */
    int is_target;    /* what the query is about */
    int is_picked;    /* to be shown */
};
