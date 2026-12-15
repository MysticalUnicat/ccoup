# Every module in src/ that has a function_main.c is a program. The others, and
# src/unmanaged/, are compiled into each of them.
MAINS := $(wildcard src/*/function_main.c)
PROGRAMS := $(MAINS:src/%/function_main.c=%)
SHARED := $(filter-out $(PROGRAMS:%=src/%/%),$(wildcard src/*/*.c))
HDRS := $(wildcard include/*/*.h src/*/*.h)
CFLAGS ?= -O2 -g -Wall

all: $(PROGRAMS)

.SECONDEXPANSION:
$(PROGRAMS): $$(wildcard src/$$@/*.c) $(SHARED) $(HDRS) Makefile
	$(CC) $(CFLAGS) -Iinclude -Isrc -o $@ $(filter %.c,$^)

clean:
	rm -f $(PROGRAMS)

.PHONY: all clean
