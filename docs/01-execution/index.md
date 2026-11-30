# 01 Execution

How does a program you write become a program that runs?

We will follow one small C program. It adds two numbers and a fixed value, prints `result=42`, and exits. Each lesson answers one question about that same program.

```text
Source files → Object files → Executable → Running program
```

## What You Need

The walkthrough uses Linux x86-64 with GCC and GNU binutils (`nm`, `objdump`, and `readelf`). You need basic programming and command-line experience. The lessons explain the C code as we use it; no assembly or debugger experience is required.

Check the tools before starting:

```bash
gcc --version
nm --version
objdump --version
readelf --version
```

Exact addresses and instructions vary by compiler. Focus on what each tool reveals rather than matching every line of output.

## Follow These Four Steps

| Step | Question | What you will do |
| --- | --- | --- |
| [1. Build a Program](01-source-to-executable.md) | How do two source files become one executable? | Run the program, then compile and link the files separately |
| [2. Read Its Instructions](02-instructions-and-control-flow.md) | What does the processor execute? | Find the addition and return instructions in the same program |
| [3. Follow a Function Call](03-function-calls-and-abi.md) | How do arguments and results move between functions? | Follow the call from `main` to `add_with_bias` and back |
| [4. Run and Exit](04-loading-and-runtime.md) | What happens when you launch the executable? | Identify its entry point and observe its exit status |

[Start with Build a Program →](01-source-to-executable.md)

All four steps use `examples/01-execution/01-source-to-executable/`. Enter that directory in the first lesson and stay there for the rest of the walkthrough. Read the lessons in order; the example's README is a quick way to run the code, not another required lesson.

## What You Should Understand Afterwards

You should be able to explain these four facts in your own words:

- Source code must be translated into machine instructions.
- Separately compiled files need linking before they form a complete executable.
- Function calls use agreed locations for arguments, a result, and a return address.
- The OS and startup code prepare a program before `main`; runtime code handles normal exit afterwards.

That is enough for a first pass. Detailed relocation formulas, stack unwinding, binary-format internals, and loader tuning can wait.

See [References](references.md) when you want more detail about a particular mechanism.

## Next Chapter

Our future KV server will follow this same build-and-run path. Next, [Processes](../02-processes/index.md) explains how the OS manages a running program.
