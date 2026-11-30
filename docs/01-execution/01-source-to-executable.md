# Build a Program

Our program calls a function in another file, prints its result, and exits. First we will run it. Then we will separate the build into two steps to see what each one does.

## 1. Read the Program

From the repository root, enter the example directory:

```bash
cd examples/01-execution/01-source-to-executable
```

Stay in this directory for all four lessons.

`main.c` contains the program's main function:

```c
#include <stdio.h>
#include "math.h"

int main(void) {
    printf("result=%d\n", add_with_bias(20, 15));
    return 0;
}
```

`printf` prints a formatted message. `%d` is replaced with the integer returned by `add_with_bias`. Returning `0` from `main` indicates success.

`math.c` supplies the calculation:

```c
#include "math.h"

int bias = 7;

int add_with_bias(int a, int b) {
    return a + b + bias;
}
```

`math.h` declares the shared variable and function:

```c
#ifndef EXAMPLE_MATH_H
#define EXAMPLE_MATH_H

extern int bias;
int add_with_bias(int a, int b);

#endif
```

The declaration tells the compiler what arguments the function accepts and what it returns. Its implementation is in `math.c`. The `#ifndef` guard prevents repeated inclusion of the header within one compilation.

Predict the printed result before building.

## 2. Build and Run

```bash
mkdir -p build
gcc -O0 -g main.c math.c -o build/program
./build/program
```

Expected output:

```text
result=42
```

The calculation is `20 + 15 + 7`. `-o` names the output file, `-O0` keeps optimization low so the code is easier to inspect, and `-g` includes debugging information. `gcc` coordinates the tools that translate and link the program.

## 3. Compile the Files Separately

The same build can be split into these commands:

```bash
gcc -O0 -g -c main.c -o build/main.o
gcc -O0 -g -c math.c -o build/math.o
gcc build/main.o build/math.o -o build/program
./build/program
```

The output is still `result=42`.

The `-c` option stops before linking. Each `.o` file is an **object file**: it contains machine instructions and information needed to connect them to other files. The last `gcc` command runs the linker to form the executable.

Notice that `main.c` compiles successfully on its own. Its header declaration tells the compiler how to call `add_with_bias`; the implementation can be connected later.

## 4. See What Is Missing

```bash
nm build/main.o
```

Among the output, look for these names:

```text
                 U add_with_bias
0000000000000000 T main
                 U printf
```

Addresses and ordering may differ. `T` means the symbol is defined in the object's code; `U` means it is referenced but not defined here. A **symbol** is a name the tools use to identify a function or variable.

The linker finds `add_with_bias` in `math.o`. The compiler driver also arranges the standard-library dependency that provides `printf`.

Try leaving out `math.o`:

```bash
gcc build/main.o -o build/incomplete
```

This command should fail with an `undefined reference` to `add_with_bias`. The compiler could check the call, but the linker could not find its implementation.

## Check Your Understanding

Why does compiling `main.c` succeed while linking it alone fails?

The declaration supplies enough information to compile the call. Linking needs the function's definition to connect that call to its implementation.

Next: [Read Its Instructions →](02-instructions-and-control-flow.md)
