CFLAGS ?= -O2 -g -Wall -Wextra
LIBS := $(shell pkg-config --libs fuse3 sqlite3)

CPPFLAGS += -Iinclude -Isrc -D_GNU_SOURCE -DFUSE_USE_VERSION=31 -MMD -MP
# MIR needs signed chars; its own warnings are not ours to fix.
MIR_CFLAGS := $(CFLAGS) -Iinclude -Isrc -std=gnu11 -fsigned-char -w -Wno-psabi -MMD -MP

# MIR's other .c files are included by these two.
MIR := src/unmanaged/mir
MIR_OBJS := build/mir.o build/c2mir.o
OBJS := $(patsubst src/ccoup/%.c,build/ccoup/%.o,$(wildcard src/ccoup/*.c))

ccoup: $(OBJS) $(MIR_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS) -lpthread -lm

build/ccoup/%.o: src/ccoup/%.c | build/ccoup
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

build/mir.o: $(MIR)/mir.c | build/ccoup
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build/c2mir.o: $(MIR)/c2mir/c2mir.c | build/ccoup
	$(CC) $(MIR_CFLAGS) -c -o $@ $<

build/ccoup:
	mkdir -p $@

test: ccoup
	sh tests/run.sh
	sh tests/write.sh
	sh tests/query.sh
	sh tests/save.sh
	sh tests/cache.sh
	sh tests/new.sh
	sh tests/modules.sh
	sh tests/paths.sh
	sh tests/options.sh
	sh tests/remove.sh
	sh tests/promote.sh
	sh tests/decls.sh
	sh tests/deps.sh
	sh tests/includes.sh
	sh tests/system.sh
	sh tests/self.sh
	sh tests/plain.sh
	sh tests/kak.sh
	sh tests/levels.sh
	sh tests/levels_save.sh
	sh tests/check.sh
	sh tests/errors.sh

clean:
	rm -rf build ccoup

-include $(OBJS:.o=.d) $(MIR_OBJS:.o=.d)

.PHONY: test clean
