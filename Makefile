CFLAGS ?= -O2 -g -Wall -Wextra
FUSE_LIBS := $(shell pkg-config --libs fuse3)

CPPFLAGS += -Iinclude -Isrc/managed -D_GNU_SOURCE -DFUSE_USE_VERSION=31 -MMD -MP
# MIR needs signed chars; its own warnings are not ours to fix.
MIR_CFLAGS := $(CFLAGS) -Iinclude -Isrc/managed -std=gnu11 -fsigned-char -w -Wno-psabi -MMD -MP

# MIR's other .c files are included by these two.
MIR := src/unmanaged/mir
MIR_OBJS := build/mir.o build/c2mir.o
OBJS := $(patsubst src/managed/%.c,build/managed/%.o,$(wildcard src/managed/*.c))

ccoup: $(OBJS) $(MIR_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(FUSE_LIBS) -lpthread -lm

build/managed/%.o: src/managed/%.c | build/managed
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

build/mir.o: $(MIR)/mir.c | build/managed
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build/c2mir.o: $(MIR)/c2mir/c2mir.c | build/managed
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build/managed:
	mkdir -p $@

test: ccoup
	sh tests/run.sh
	sh tests/write.sh
	sh tests/query.sh
	sh tests/new.sh
	sh tests/promote.sh
	sh tests/decls.sh
	sh tests/deps.sh
	sh tests/includes.sh
	sh tests/system.sh
	sh tests/self.sh

clean:
	rm -rf build ccoup

-include $(OBJS:.o=.d) $(MIR_OBJS:.o=.d)

.PHONY: test clean
