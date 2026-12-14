# 02 Processes

What does the operating system manage when a program runs?

In Chapter 1, we followed one C program from source files to an executable and then into `main`. We saw how it calculated an answer and returned an exit status. Now we will look at the running program from the operating system's side.

We will begin with a program that prints its identity and waits. Then we will write a small parent program that starts another program, collects its result, and captures its output. Once that lifecycle makes sense, we will explain the kernel services behind it and compare processes with threads.

```text
Observe a process → Create a child → Collect its output → Explain the OS boundary
                                                               ↓
                                                    Compare with threads
```

## What You Need

The walkthrough uses Linux, including WSL2, with GCC and Make. You need the programming and command-line basics used in Chapter 1. Python 3 runs the example checks. `ps` and `/proc` let us inspect the running process; `strace` is optional.

```bash
uname -srmo
gcc --version
make --version
python3 --version
```

Use an ordinary shell with standard input, output, and error open. The first lesson uses two terminal windows so one can inspect a program running in the other. None of the required steps needs administrator access. Addresses and PIDs will differ from the examples.

## Follow These Five Steps

| Step | Question | What you will do |
| --- | --- | --- |
| [1. Meet a Running Process](01-process-model.md) | What exists while a program runs? | Inspect a program's identity, state, and memory mappings |
| [2. Create and Finish a Child](02-process-lifecycle.md) | How can one program run another? | Follow `fork`, private memory, `exec`, and `waitpid` |
| [3. Collect the Child's Output](03-process-communication.md) | How can separate processes exchange data? | Add a pipe and follow its descriptors and bytes |
| [4. Ask the Operating System](04-system-calls.md) | How does our program use protected resources? | Connect the code to system calls and blocking |
| [5. Compare Processes with Threads](05-threads-and-scheduling.md) | What changes when execution streams share memory? | Run two threads, protect a counter, and explain scheduling |

The first four lessons stay in `examples/02-processes/01-process-supervisor/`. That directory contains three stages of the same exercise: `process.c` lets us observe a running process, `start.c` introduces the child lifecycle, and `launcher.c` adds output capture. An optional `stop.c` extension explores shutdown by letting the parent terminate and reap its child. The final lesson uses the thread-counter practice example.

[Start with Meet a Running Process →](01-process-model.md)

## Where This Leads

Our eventual KV server will be a running process with memory, open connections, execution threads, and a termination policy. Understanding how those pieces fit together will help us decide what the server shares, what it isolates, and what it must clean up.

This chapter takes time to establish that model. Page-table details belong to Chapter 3, and a deeper treatment of synchronization belongs to Chapter 4. The [references](references.md) collect those extensions and the more advanced scheduling and IPC topics.
