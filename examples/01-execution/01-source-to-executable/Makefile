CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g -O0

.PHONY: all run inspect check clean
all: build/program

build:
	mkdir -p $@

build/%.o: %.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build/program: build/main.o build/math.o
	$(CC) $^ -o $@

run: build/program
	./build/program

inspect: build/program
	nm build/main.o
	objdump -d -M intel --disassemble=add_with_bias build/program

check: build/program
	test "$$(./build/program)" = 'result=42'
	@if $(CC) build/main.o -o build/incomplete >build/missing.log 2>&1; then \
		echo 'Expected linking without math.o to fail'; exit 1; fi
	grep 'undefined reference.*add_with_bias' build/missing.log

clean:
	rm -rf build

-include build/main.d build/math.d
