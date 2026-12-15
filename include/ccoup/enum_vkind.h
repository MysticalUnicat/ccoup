// ccoup
#pragma once
enum vkind {
    V_NONE,
    V_QUERY,       /* /query */
    V_QUERY_TYPE,  /* /query/<type> */
    V_VIEW,        /* /query/<type>/<name>.c or /src/managed.c */
    V_FAILED,      /* /query/failed */
    V_FAILED_VIEW, /* /query/failed/<id> */
    V_FAILED_FILE, /* /query/failed/<id>/<file> */
};
