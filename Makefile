# Build and test the pizza ordering system.
CC = gcc
PYTHON ?= python
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
SOURCES = $(wildcard src/*.c)

.PHONY: all test clean
all: build/pizza.exe

build/pizza.exe: $(SOURCES) include/pizza.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -o $@

build/test_modules.exe: tests/test_modules.c src/account.c src/menu.c src/pricing.c src/statistics.c src/utils.c include/pizza.h
	mkdir -p build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test: all build/test_modules.exe
	./build/test_modules.exe
	$(PYTHON) tests/test_cli.py build/pizza.exe

clean:
	$(RM) build/pizza.exe build/test_modules.exe
