# Compiles every .c under src/ into one executable.
SRCS := $(shell find src -name '*.c')
CFLAGS ?= -O2 -Wall
demo: $(SRCS)
	$(CC) $(CFLAGS) -Iinclude -Isrc/managed -o $@ $(SRCS)
clean:
	rm -f demo
.PHONY: clean
