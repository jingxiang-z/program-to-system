# Read Its Instructions

We built an executable that prints `result=42`. What does the processor actually execute when it calculates that result?

Continue in the same example directory. If you have not built the program yet, complete [Build a Program](01-source-to-executable.md) first.

## 1. Look Inside One Function

```bash
objdump -d -M intel --disassemble=add_with_bias build/program
```

`objdump` reads the executable. `-d` displays machine instructions as assembly text, `-M intel` selects one x86 notation, and `--disassemble=add_with_bias` limits the view to our function.

Each instruction line has an address, encoded bytes, and a readable operation. You do not need to understand every line. Look for these operations:

| Operation | What to notice |
| --- | --- |
| `mov` | Copies a value between registers or between a register and memory |
| `add` | Adds values |
| `ret` | Returns control to the caller |

There are also instructions that set up and restore temporary storage. We will connect those to function calls in the next lesson.

## 2. Connect the Instructions to the Calculation

The source says:

```c
return a + b + bias;
```

The generated instructions obtain `a` and `b`, add them, obtain `bias`, add it, and leave the result where the caller expects it. The exact instruction sequence can vary while carrying out the same calculation.

The working values often live in **registers**, small named storage locations used directly by instructions. In the output, names such as `eax`, `edx`, and `edi` refer to registers or parts of registers. Other operands refer to values in memory.

In Intel notation, the destination comes first: `add eax,edx` adds the value in `edx` to `eax` and leaves the result in `eax`. Square brackets indicate a memory access:

```asm
mov eax,DWORD PTR [rbp-0x8]   ; copy a 4-byte value from memory into eax
```

Here, `rbp-0x8` identifies a memory location, and `DWORD PTR` specifies the size of the value to read. The next lesson explains how that location belongs to the function's stack storage. Registers are inside the CPU; the stack is in memory. Instructions copy values between them.

The register `eax` holds the integer result when this function returns. Here, that result is 42.

## 3. Source Code and Instructions Are Different Views

A single source expression can require several instructions. A compiler can also simplify expressions, combine operations, or eliminate work. Assembly is a readable representation of machine instructions; it does not have a one-to-one relationship with source lines.

The **instruction set architecture**, or ISA, defines the operations a processor understands. This example targets x86-64. An Arm executable uses different instructions, even if it comes from the same C source.

For sequential execution, the processor proceeds to the next instruction. Jumps and branches change which instruction comes next; these are how compiled programs implement choices and loops. Our calculation has no `if` or loop, so we can focus on a straight sequence ending in a return.

## Check Your Understanding

Can you find the additions and the return in your output? Which names refer to registers?

You do not need to memorize the entire listing. The goal is to connect a familiar calculation to the smaller operations the processor executes.

Next: [Follow a Function Call →](03-function-calls-and-abi.md)
