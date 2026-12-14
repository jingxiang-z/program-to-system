CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g -O0

.PHONY: all check clean
all: build/process build/start build/launcher build/stop

build/%: %.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@

check: all
	python3 check.py

clean:
	rm -rf build
