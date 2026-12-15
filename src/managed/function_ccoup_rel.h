// ccoup
#pragma once
/* FUSE paths start with '/'; turn them into paths relative to ccoup_root_fd. */
static const char *ccoup_rel(const char *path)
{
    while (*path == '/')
        path++;
    return *path ? path : ".";
}
