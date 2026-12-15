// ccoup
#pragma once
/* FUSE paths start with '/'; turn them into paths relative to root_fd. */
static const char *rel(const char *path)
{
    while (*path == '/')
        path++;
    return *path ? path : ".";
}
