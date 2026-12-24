// ccoup
#pragma once
enum ccoup_vkind {
  CCOUP_V_NONE,
  CCOUP_V_QUERY,        /* /query */
  CCOUP_V_PROJECT,      /* /query/.ccoup, a link that says which project this is */
  CCOUP_V_SETTINGS,     /* /query/<key>=<level>, and more of them below it */
  CCOUP_V_QUERY_TYPE,   /* /query/<type>, also below settings */
  CCOUP_V_MODULES,      /* /query/module, also below settings */
  CCOUP_V_VIEW,         /* /query/<type>/<name>.c, /query/module/<module>.c, /query/src.c,
                         * the same below settings, /src/<module>.c or /src.c */
  CCOUP_V_ERRORS,       /* /query/errors */
  CCOUP_V_ERRORS_DIR,   /* /query/errors/<directory of the project> */
  CCOUP_V_ERRORS_FILE,  /* /query/errors/<file of the project> */
  CCOUP_V_FAILED,       /* /query/failed */
  CCOUP_V_FAILED_VIEW,  /* /query/failed/<id> */
  CCOUP_V_FAILED_FILE,  /* /query/failed/<id>/<file> */
  CCOUP_V_SAVED,        /* /query/saved */
  CCOUP_V_SAVED_VIEW,   /* /query/saved/<id> */
  CCOUP_V_SAVED_FILE,   /* /query/saved/<id>/report */
  CCOUP_V_CHECK,        /* /query/check */
  CCOUP_V_CHECK_FILE,   /* /query/check/<id>.c, to write a view to without saving it */
  CCOUP_V_CHECKED,      /* /query/checked */
  CCOUP_V_CHECKED_VIEW, /* /query/checked/<id> */
  CCOUP_V_CHECKED_FILE, /* /query/checked/<id>/report */
};
