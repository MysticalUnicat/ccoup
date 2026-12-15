// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "function_is_under_query.h"
#include "function_rel.h"
#include "function_render_prefix.h"
#include "function_virtual_kind.h"
static int cc_getattr(const char *path, struct stat *st, struct fuse_file_info *fi)
{
    (void)fi;
    char prefix[NAME_MAX + 1];
    switch (virtual_kind(path, prefix, sizeof prefix)) {
    case V_QUERY:
    case V_QUERY_PREFIX:
        memset(st, 0, sizeof *st);
        st->st_mode = S_IFDIR | 0555;
        st->st_nlink = 2;
        st->st_uid = getuid();
        st->st_gid = getgid();
        return 0;
    case V_PREFIX_FILE: {
        struct buf b = {0};
        int rc = render_prefix(prefix, &b);
        free(b.data);
        if (rc)
            return rc;
        memset(st, 0, sizeof *st);
        st->st_mode = S_IFREG | 0444;
        st->st_nlink = 1;
        st->st_size = (off_t)b.len;
        st->st_uid = getuid();
        st->st_gid = getgid();
        clock_gettime(CLOCK_REALTIME, &st->st_mtim);
        st->st_ctim = st->st_atim = st->st_mtim;
        return 0;
    }
    case V_NONE:
        if (is_under_query(path))
            return -ENOENT;
        break;
    }
    return fstatat(root_fd, rel(path), st, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
}
