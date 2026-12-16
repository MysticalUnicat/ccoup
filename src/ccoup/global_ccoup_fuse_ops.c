// ccoup
#include "ccoup/global_ccoup_fuse_ops.h"
#include <fuse3/fuse.h>
#include "function_ccoup_fuse_chmod.h"
#include "function_ccoup_fuse_create.h"
#include "function_ccoup_fuse_destroy.h"
#include "function_ccoup_fuse_flush.h"
#include "function_ccoup_fuse_fsync.h"
#include "function_ccoup_fuse_getattr.h"
#include "function_ccoup_fuse_init.h"
#include "function_ccoup_fuse_mkdir.h"
#include "function_ccoup_fuse_open.h"
#include "function_ccoup_fuse_read.h"
#include "function_ccoup_fuse_readdir.h"
#include "function_ccoup_fuse_readlink.h"
#include "function_ccoup_fuse_release.h"
#include "function_ccoup_fuse_rename.h"
#include "function_ccoup_fuse_rmdir.h"
#include "function_ccoup_fuse_symlink.h"
#include "function_ccoup_fuse_truncate.h"
#include "function_ccoup_fuse_unlink.h"
#include "function_ccoup_fuse_utimens.h"
#include "function_ccoup_fuse_write.h"
const struct fuse_operations ccoup_fuse_ops = {
  .init = ccoup_fuse_init,
  .destroy = ccoup_fuse_destroy,
  .getattr = ccoup_fuse_getattr,
  .readdir = ccoup_fuse_readdir,
  .open = ccoup_fuse_open,
  .create = ccoup_fuse_create,
  .read = ccoup_fuse_read,
  .write = ccoup_fuse_write,
  .flush = ccoup_fuse_flush,
  .release = ccoup_fuse_release,
  .fsync = ccoup_fuse_fsync,
  .truncate = ccoup_fuse_truncate,
  .mkdir = ccoup_fuse_mkdir,
  .unlink = ccoup_fuse_unlink,
  .rmdir = ccoup_fuse_rmdir,
  .rename = ccoup_fuse_rename,
  .chmod = ccoup_fuse_chmod,
  .utimens = ccoup_fuse_utimens,
  .symlink = ccoup_fuse_symlink,
  .readlink = ccoup_fuse_readlink,
};
