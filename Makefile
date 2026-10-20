CC      ?= cc
CFLAGS  ?= -O2 -g -Wall -Wextra
LDFLAGS ?=
LIBS    ?= -lsqlite3

all: inventory

inventory: src/main.c src/stock.c src/stock.h
	$(CC) $(CFLAGS) -o $@ src/main.c src/stock.c $(LDFLAGS) $(LIBS)

test: inventory
	sh tests/run.sh ./inventory

clean:
	rm -f inventory

.PHONY: all test clean
