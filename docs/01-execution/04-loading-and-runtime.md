# Run and Exit

We know how the executable was built and how its functions cooperate. One question remains: what happens when we type `./build/program`?

Continue in the same example directory. This lesson still uses the same executable.

## 1. A File Becomes a Running Program

```bash
./build/program
```

Before this command, `build/program` is a file containing instructions, data, and information about how to load it. To run it, the operating system prepares the program's memory mappings, a stack, and initial execution state. The program's code and data as arranged in process memory are called its **process image**.

On Linux, a shell commonly creates a child process with `fork`. The child calls `execve`, which replaces its process image with the requested program while keeping its PID. Creating the child and replacing its image are separate steps. We will study that process lifecycle in Chapter 2.

The OS maps the executable's code and data into memory. For a dynamically linked program like our usual build, a user-space dynamic linker also loads required shared libraries and resolves the references needed at runtime. That is how our program can use the system's C library.

## 2. Find Where Execution Starts

Predict whether the executable starts directly at `main`, then compare these two commands:

```bash
readelf -h build/program | grep 'Entry point'
nm -n build/program | grep -E ' (_start|main)$'
```

The first command shows the executable's recorded entry point. The second shows the addresses recorded for `_start` and `main`.

For this ordinary Linux C build, the entry matches `_start`, and `main` is elsewhere. If the executable is position-independent, these recorded addresses are adjusted by its load address at runtime; the relationship between them still holds.

The toolchain supplies `_start`. The **runtime** is supporting code that helps a program start, operate, and finish; for this C program, it includes startup support and library services such as `printf`. Startup and runtime code prepare the environment in which `main` can run, including arranging its arguments and initializing required library state. For a dynamic executable, the dynamic linker runs before control reaches the executable's own entry point.

The useful sequence is:

```text
OS loads the image
    → dynamic linker prepares shared libraries
    → executable startup code
    → main
```

You do not need to memorize the internal startup functions. Remember that `main` is called after preparation has already happened.

## 3. Observe Normal Exit

Run these commands one after the other:

```bash
./build/program
echo $?
```

Expected output:

```text
result=42
0
```

`echo $?` prints the exit status of the preceding command. Our `main` returns 0, so the shell sees success.

The printed answer and the exit status serve different purposes: `42` is our calculation's result; `0` reports success to the caller. Nonzero exit statuses usually indicate an error or another documented outcome. Their specific meanings depend on the program.

Returning from `main` hands control back to the C runtime. The runtime performs normal cleanup, including handling buffered output, then asks the OS to terminate the program. The shell can then report its status.

Try changing `return 0;` to `return 7;` in `main.c`, rebuilding with the first lesson's build command, and running the two commands above again. The calculation still prints 42, but the exit status becomes 7. Restore `return 0;` and rebuild afterwards.

## Put the Chapter Together

Our small program has now crossed four boundaries:

1. The compiler and assembler translate source into object files.
2. The linker connects those files into an executable.
3. The OS, dynamic linker, and startup code prepare it to run.
4. The processor executes its instructions; calls exchange values, and runtime code handles normal termination.

Explain why compiling `main.c` alone succeeds, how the function receives 20 and 15, and why execution needs preparation before `main`. If those points make sense, you have the foundation this chapter aims to establish.

Continue to [Chapter 2: Processes →](../02-processes/index.md), or return to the [chapter overview](index.md) to review the four steps.
