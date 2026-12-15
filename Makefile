CFLAGS ?= -O2 -g -Wall -Wextra
FUSE_CFLAGS := $(shell pkg-config --cflags fuse3)
FUSE_LIBS := $(shell pkg-config --libs fuse3)

MIR := third_party/mir
# MIR needs signed chars; its own warnings are not ours to fix.
MIR_CFLAGS := $(CFLAGS) -std=gnu11 -fsigned-char -w -Wno-psabi -I$(MIR)
MIR_FILES := $(shell find $(MIR) -name '*.[ch]')

OBJS := build/ccoup.o build/parse.o build/decl_cache.o build/mir.o build/c2mir.o

ccoup: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(FUSE_LIBS) -lpthread -lm

build/ccoup.o: src/ccoup.c src/parse.h src/decl_cache.h | build
	$(CC) $(CFLAGS) $(FUSE_CFLAGS) -c -o $@ $<

build/decl_cache.o: src/decl_cache.c src/decl_cache.h src/parse.h | build
	$(CC) $(CFLAGS) -c -o $@ $<

build/parse.o: src/parse.c src/parse.h $(MIR)/c2mir/c2mir.h $(MIR)/mir.h | build
	$(CC) $(CFLAGS) -isystem $(MIR) -c -o $@ $<

build/mir.o: $(MIR)/mir.c $(MIR_FILES) | build
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build/c2mir.o: $(MIR)/c2mir/c2mir.c $(MIR_FILES) | build
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build:
	mkdir -p $@

test: ccoup
	sh tests/run.sh
	sh tests/decls.sh

clean:
	rm -rf build ccoup

.PHONY: test clean
