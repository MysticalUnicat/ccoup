// ccoup
#pragma once
/* What to do with a cache that was made with other -D options. */
enum ccoup_db_mode {
  CCOUP_DB_SHARE, /* do without it */
  CCOUP_DB_QUERY, /* use its options if none are given, else make it again */
  CCOUP_DB_MOUNT, /* make it again in any case, and keep others out */
};
