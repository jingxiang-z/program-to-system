# Source to Executable

This is the one example used throughout [Chapter 1](../../../docs/01-execution/index.md). It calls a function in another file, prints `result=42`, and exits successfully.

## Run It

From the repository root:

```bash
cd examples/01-execution/01-source-to-executable
make run
```

Expected program output:

```text
result=42
```

You need Linux x86-64, GCC, and Make. The chapter's inspection commands also use GNU binutils (`nm`, `objdump`, and `readelf`). A debugger is not required.

## The Three Source Files

| File | Purpose |
| --- | --- |
| `main.c` | Calls `add_with_bias(20, 15)` and prints the result |
| `math.c` | Defines the function and the fixed `bias` of 7 |
| `math.h` | Declares the shared function and variable |

The Makefile compiles the two `.c` files into `build/main.o` and `build/math.o`, then links them into `build/program`.

## Follow the Walkthrough

Start with [Build a Program](../../../docs/01-execution/01-source-to-executable.md). It explains the source and shows the individual compiler commands. Continue through the next three lessons in the same directory, using the same executable.

## Useful Commands

| Command | Purpose |
| --- | --- |
| `make run` | Build and run the program |
| `make inspect` | Show the names referenced by `main.o` and the instructions for `add_with_bias` |
| `make check` | Check the result and confirm that linking without the function definition fails |
| `make clean` | Remove the generated `build/` directory |

These commands are shortcuts. The walkthrough introduces the underlying tools one at a time and explains what to notice in their output.
