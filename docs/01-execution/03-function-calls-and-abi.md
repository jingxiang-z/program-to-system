# Follow a Function Call

`main` and `add_with_bias` were compiled separately. How does one pass values to the other and receive the answer?

Continue in the same example directory, using the executable from the first lesson.

## 1. Find the Call

```bash
objdump -d -M intel --disassemble=main build/program
```

Find the `call` whose target is labeled `add_with_bias`. Nearby instructions prepare the two arguments. On our Linux x86-64 System V platform, the relevant instructions commonly look like:

```asm
mov esi,0xf
mov edi,0x14
call ... <add_with_bias>
```

This is an excerpt; your addresses and surrounding instructions may differ. `0xf` is hexadecimal for 15, and `0x14` is hexadecimal for 20.

The first integer argument is in `edi` and the second is in `esi`. Their preparation can appear in either order; their agreed locations determine which is which.

## 2. Follow the Result Back

Both functions follow a **calling convention**: an agreement about where arguments go, where results return, and which values must be preserved. This convention is part of the platform's **application binary interface**, or ABI.

For this call:

```text
main                          add_with_bias
edi = 20  ──────────────────→ a
esi = 15  ──────────────────→ b
                              a + b + bias = 42
          ←────────────────── eax = 42
```

After the function returns, `main` uses that result as the integer argument to `printf`. Find the following call to `printf` in the same disassembly.

The CPU defines the registers and instructions. The calling convention chooses how functions use them together. Another platform can choose different argument locations.

## 3. Know Where to Return

When x86-64 executes `call`, it saves the address of the instruction to resume at and transfers control to the function. That saved address is the **return address**. `ret` uses it to resume the caller.

The return address is stored on the **stack**, a memory area used to keep temporary state for calls. Each thread has its own stack, shared by that thread's function calls. A function can also use stack space for local values and saved registers. The state associated with one active call is often called its **stack frame**.

Two CPU registers help locate this storage. The **stack pointer**, `rsp`, holds the memory address of the current top of the stack. A **frame pointer**, `rbp` in this build, provides a stable reference point for the current function's stored values. The stack grows toward lower addresses on this platform.

## 4. Look at This Function's Stack

Look again at `add_with_bias`:

```bash
objdump -d -M intel --disassemble=add_with_bias build/program
```

The relevant setup in our unoptimized build looks like this:

```asm
push rbp                      ; save main's frame pointer on the stack
mov rbp,rsp                   ; establish this function's frame pointer
mov DWORD PTR [rbp-0x4],edi    ; copy a = 20 into stack memory
mov DWORD PTR [rbp-0x8],esi    ; copy b = 15 into stack memory
```

For a 64-bit register, `push` moves `rsp` down by 8 bytes and stores the register's value there. `mov rbp,rsp` then copies that stack address into `rbp`. After storing the parameters, the relevant memory looks like:

```text
Higher addresses

rbp + 8     return address: resume main after the call
rbp         saved main's frame pointer
rbp - 4     a = 20  (4 bytes)
rbp - 8     b = 15  (4 bytes)

Lower addresses
```

The parameters already arrived in registers; copying them to memory is a compiler choice in this build. An optimized version can calculate directly using registers. The global variable `bias` lives elsewhere in memory.

Once the result is in `eax`, this function finishes with:

```asm
pop rbp                       ; restore main's frame pointer
ret                           ; resume main using the saved return address
```

`pop rbp` reads the top stack value into `rbp` and moves `rsp` up by 8 bytes. That leaves `rsp` pointing to the return address, which `ret` consumes. **The result, 42, stays in the CPU register `eax`; the return address comes from stack memory.**

This layout describes the build we inspected. Frame pointers and stack copies are compiler choices, so other builds can look different.

## Check Your Understanding

What three things let this call work?

The functions agree on argument and result locations, `call` preserves a return address, and the function restores the required state before returning. That is enough to follow this example without memorizing the full ABI.

Next: [Run and Exit →](04-loading-and-runtime.md)
