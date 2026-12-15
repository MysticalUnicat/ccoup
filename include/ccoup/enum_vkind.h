// ccoup
#pragma once
enum vkind {
    V_NONE,
    V_QUERY,        /* /query */
    V_QUERY_PREFIX, /* /query/prefix */
    V_PREFIX_FILE,  /* /query/prefix/<prefix>.c */
    V_FAILED,       /* /query/failed */
    V_FAILED_VIEW,  /* /query/failed/<id> */
    V_FAILED_FILE,  /* /query/failed/<id>/<file> */
};
