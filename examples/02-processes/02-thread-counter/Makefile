CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g -O2

.PHONY: all check clean
all: build/thread-counter

build/thread-counter: counter.c
	mkdir -p build
	$(CC) $(CFLAGS) -pthread $< -o $@

check: build/thread-counter
	output=$$(./build/thread-counter) && test "$$output" = 'counter=200000'

clean:
	rm -rf build
