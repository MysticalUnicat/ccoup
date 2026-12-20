// ccoup
#pragma once
enum ccoup_vkind {
  CCOUP_V_NONE,
  CCOUP_V_QUERY,       /* /query */
  CCOUP_V_PROJECT,     /* /query/.ccoup, a link that says which project this is */
  CCOUP_V_QUERY_TYPE,  /* /query/<type> */
  CCOUP_V_MODULES,     /* /query/module */
  CCOUP_V_VIEW,        /* /query/<type>/<name>.c, /query/module/<module>.c, /query/src.c,
                        * /src/<module>.c or /src.c */
  CCOUP_V_FAILED,      /* /query/failed */
  CCOUP_V_FAILED_VIEW, /* /query/failed/<id> */
  CCOUP_V_FAILED_FILE, /* /query/failed/<id>/<file> */
  CCOUP_V_SAVED,       /* /query/saved */
  CCOUP_V_SAVED_VIEW,  /* /query/saved/<id> */
  CCOUP_V_SAVED_FILE,  /* /query/saved/<id>/report */
};
