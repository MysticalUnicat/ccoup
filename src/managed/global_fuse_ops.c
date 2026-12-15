// ccoup
#include "ccoup/global_fuse_ops.h"
#include <fuse3/fuse.h>
#include "function_cc_chmod.h"
#include "function_cc_create.h"
#include "function_cc_flush.h"
#include "function_cc_fsync.h"
#include "function_cc_getattr.h"
#include "function_cc_init.h"
#include "function_cc_mkdir.h"
#include "function_cc_open.h"
#include "function_cc_read.h"
#include "function_cc_readdir.h"
#include "function_cc_readlink.h"
#include "function_cc_release.h"
#include "function_cc_rename.h"
#include "function_cc_rmdir.h"
#include "function_cc_symlink.h"
#include "function_cc_truncate.h"
#include "function_cc_unlink.h"
#include "function_cc_utimens.h"
#include "function_cc_write.h"
const struct fuse_operations fuse_ops = {
    .init = cc_init,
    .getattr = cc_getattr,
    .readdir = cc_readdir,
    .open = cc_open,
    .create = cc_create,
    .read = cc_read,
    .write = cc_write,
    .flush = cc_flush,
    .release = cc_release,
    .fsync = cc_fsync,
    .truncate = cc_truncate,
    .mkdir = cc_mkdir,
    .unlink = cc_unlink,
    .rmdir = cc_rmdir,
    .rename = cc_rename,
    .chmod = cc_chmod,
    .utimens = cc_utimens,
    .symlink = cc_symlink,
    .readlink = cc_readlink,
};
