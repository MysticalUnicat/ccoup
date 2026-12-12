CFLAGS ?= -O2 -g -Wall -Wextra
FUSE_CFLAGS := $(shell pkg-config --cflags fuse3)
FUSE_LIBS := $(shell pkg-config --libs fuse3)

ccoup: src/ccoup.c
	$(CC) $(CFLAGS) $(FUSE_CFLAGS) -o $@ $< $(FUSE_LIBS)

test: ccoup
	sh tests/run.sh

clean:
	rm -f ccoup

.PHONY: test clean
