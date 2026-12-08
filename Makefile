CC ?= cc
CFLAGS ?= -O3
WARNINGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
SOURCES = gate.c format.c model.c evaluate.c policy.c

.PHONY: all test clean
all: margin-gate

margin-gate: $(SOURCES) gate.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(SOURCES) $(LDFLAGS) -o $@

test: margin-gate
	sh tests/smoke.sh

clean:
	rm -f margin-gate
