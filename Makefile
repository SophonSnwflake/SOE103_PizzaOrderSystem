# Build the main program and the C module tests.
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
SOURCES = $(wildcard src/*.c)

.PHONY: all test-modules clean
all: build/pizza.exe

build/pizza.exe: $(SOURCES) include/pizza.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -o $@

build/test_modules.exe: tests/test_modules.c src/account.c src/menu.c src/pricing.c src/statistics.c src/utils.c include/pizza.h
	mkdir -p build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test-modules: build/test_modules.exe
	./build/test_modules.exe

clean:
	$(RM) build/pizza.exe build/test_modules.exe
