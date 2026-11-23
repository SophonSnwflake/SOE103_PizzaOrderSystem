CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
SOURCES = $(wildcard src/*.c)

.PHONY: all test clean
all: build/pizza.exe

build/pizza.exe: $(SOURCES) include/pizza.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -o $@

test: all
	python tests/test_cli.py build/pizza.exe

clean:
	$(RM) build/pizza.exe
