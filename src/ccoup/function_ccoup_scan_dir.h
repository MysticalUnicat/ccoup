// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ccoup/global_ccoup_namespaces.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_node.h"
#include "function_ccoup_is_forward.h"
#include "function_ccoup_namespace_of.h"
static int ccoup_scan_dir(struct ccoup_graph *g, const char *dir, int in_src) {
  int fd = openat(ccoup_root_fd, dir, O_RDONLY | O_DIRECTORY);
  if (fd < 0) {
    return 0; /* missing directory: nothing to scan */
  }
  DIR *d = fdopendir(fd);
  if (!d) {
    close(fd);
    return -errno;
  }
  struct dirent *e;
  while ((e = readdir(d))) {
    const char *name, *dot = strrchr(e->d_name, '.');
    int ns = ccoup_namespace_of(e->d_name, &name);
    if (ns < 0 || !dot || (strcmp(dot, ".c") && strcmp(dot, ".h"))) {
      continue;
    }
    if (ccoup_is_forward(ns, in_src)) {
      continue;
    }
    char path[PATH_MAX], type[16], symbol[NAME_MAX + 1];
    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    snprintf(type, sizeof type, "%.*s", (int)strlen(ccoup_namespaces[ns]) - 1, ccoup_namespaces[ns]);
    snprintf(symbol, sizeof symbol, "%.*s", (int)(dot - name), name);
    ccoup_add_node(g, &(struct ccoup_node){
                        .path = path,
                        .type = type,
                        .name = symbol,
                        .ns = ns,
                        .where = !in_src                  ? 0
                                 : strcmp(dot, ".h") == 0 ? 1
                                                          : 2,
                      });
  }
  closedir(d);
  return g->rc;
}
