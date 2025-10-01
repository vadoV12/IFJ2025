# Makefile
# Řešení IFJ, 23.9.2025
# Autor: Andrej Vadovsky,xvadova00,FIT
CC=gcc
CFLAGS=-std=c11 -pedantic -Wall -Wextra -O2
DFLAGS=-g
LDFLAGS=-lm

.PHONY: all debug clean

all:maxwordcount

maxwordcount: maxwordcount.o symtable.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

maxwordcount.o: maxwordcount.c symtable.h
	$(CC) $(CFLAGS) -c $< -o $@

symtable.o: symtable.c symtable.h
	$(CC) $(CFLAGS) -c $< -o $@

debug: DFLAGS+=-DDEBUG
debug: maxwordcount symtable

clean:
	rm -f *.o maxwordcount

