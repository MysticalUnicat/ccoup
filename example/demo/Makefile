# Compiles every .c in src/managed/ and src/unmanaged/ into one executable.
SRCS := $(wildcard src/managed/*.c src/unmanaged/*.c)
CFLAGS ?= -O2 -Wall
demo: $(SRCS)
	$(CC) $(CFLAGS) -Iinclude -Isrc/managed -o $@ $(SRCS)
clean:
	rm -f demo
.PHONY: clean
