// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stddef.h>
static void *ccoup_fuse_init(struct fuse_conn_info *conn, struct fuse_config *cfg)
{
    (void)conn;
    cfg->use_ino = 0;
    cfg->kernel_cache = 0;
    cfg->attr_timeout = 0;    /* query output changes with the tree */
    cfg->entry_timeout = 0;
    cfg->negative_timeout = 0;
    return NULL;
}
