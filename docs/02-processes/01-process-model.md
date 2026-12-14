# Meet a Running Process

At the end of Chapter 1, our program printed an answer and exited. It finished too quickly for us to inspect much of its life. We will start this chapter with a program that waits, giving us time to see what the operating system knows about it.

## 1. Read and Run the Program

From the repository root, enter the core example directory:

```bash
cd examples/02-processes/01-process-supervisor
make
```

Stay here for the first four lessons. `make` builds the small programs we will use as the chapter progresses, including the optional shutdown extension in the next lesson.

The first one, `process.c`, contains:

```c
int main(void)
{
    int value = 42;
    printf("pid=%ld parent=%ld\n", (long)getpid(), (long)getppid());
    printf("value=%d address=%p\n", value, (void *)&value);
    printf("Press Enter to finish.\n");
    (void)getchar();
    printf("value is still %d\n", value);
    return 0;
}
```

The complete file includes the headers for these functions. `getpid` returns this process's ID, and `getppid` returns its parent's ID. `%p` prints an address; `(void *)&value` supplies the pointer in the form `printf` expects. `getchar` waits for input from our terminal.

Run it, but leave it waiting at the prompt:

```bash
./build/process
```

Your output will have this shape:

```text
pid=12345 parent=12000
value=42 address=0x7ffd12345678
Press Enter to finish.
```

The numbers and address are examples. Use the PID printed by your own run in the following commands.

## 2. Find It from Another Terminal

Open a second terminal and set a shell variable to that PID:

```bash
process_pid=12345   # replace with your program's PID
ps -o pid,ppid,stat,comm -p "$process_pid"
```

The row identifies our running instance of `process`. `PID` is its ID; `PPID` is its parent's ID. In this ordinary launch, the parent will usually be the shell that started it. `COMM` shows the command name.

The `STAT` column will commonly contain `S` while the program waits for terminal input. This means it is sleeping in an interruptible wait. It still exists, and its variable still has a value, but it does not need to occupy a CPU while it waits. Other status letters can appear alongside `S`.

This gives us the first distinction: **a process can exist without currently executing instructions on a CPU.** The OS retains enough state to resume it when input arrives.

## 3. Separate the File from the Running Instance

`build/process` is an executable file. It contains instructions, data, and loading information. The process we just inspected is one live instance of that program.

While it runs, the OS manages more than the executable's bytes:

| Part | What it means for this program |
| --- | --- |
| Identity | Its PID and parent relationship |
| Memory | Its code, library mappings, and working data, including `value` |
| Execution state | Where execution should resume and the registers needed to continue |
| Open resources | Its connections to terminal input, output, and error |
| Authority | The credentials and permissions under which its requests run |

A process is the context that holds these pieces together. It is useful to think of it as a running program together with its OS-managed resources. Later we will distinguish the thread that executes instructions from the process whose resources it uses.

You can launch `./build/process` in another terminal too. It runs the same executable but receives a different PID and its own working state. Finish that extra instance with Enter before continuing.

## 4. Look at Its Memory View

`/proc` is a **virtual filesystem** through which Linux exposes kernel-maintained information. Its process directories, `/proc/<PID>/`, describe individual processes. Much of the information is generated when you read it, rather than stored as ordinary files on disk. Access depends on permissions; here we are inspecting our own process.

We will read its `maps` file, which lists memory regions and their permissions. It describes the process's memory layout, rather than showing the contents of variables such as `value`.

In the inspection terminal, run:

```bash
cat /proc/"$process_pid"/maps
```

On Linux, `/proc/PID/maps` describes that process's mapped address ranges. A row looks roughly like this:

```text
address-range             permissions  offset  device  inode  pathname
```

Look for mappings whose pathname names `build/process`, mappings for libraries, and a row labeled `[stack]`. Our local variable `value` uses stack storage in this build. Its printed address should fall inside that stack range.

The permissions include `r` for readable, `w` for writable, and `x` for executable. A final `p` marks a private mapping; `s` marks a shared mapping. Some code is readable and executable, while the stack is normally readable and writable.

These ranges form part of the process's **virtual address space**: the addresses it can use, their permissions, and what backs them. A pointer such as `&value` is interpreted within this address space. The OS and hardware connect valid accesses to backing memory; the listing is not a picture of one solid private block of physical RAM.

Two consequences will matter in the next lesson. First, equal numeric pointers in different processes do not establish that the processes share a variable. Second, a private mapping can use shared physical backing temporarily while still providing private-write behavior. Chapter 3 will explain the translation machinery behind this.

## 5. Let It Finish

Return to the first terminal and press Enter. The program prints:

```text
value is still 42
```

It then returns 0, just like the program in Chapter 1. The OS releases its execution and address-space resources. The parent can collect its termination status, which we will make explicit in the next lesson.

If you repeat the `ps` command after the shell has collected the result, the row should be gone. The executable file is still there and can be launched again. A later launch is a new process, even though it uses the same file; PID numbers can eventually be reused.

## Check Your Understanding

How can the program keep `value` while it is not running on a CPU?

Its memory and saved execution state remain part of the live process. Waiting for input suspends execution; it does not end the process. When input arrives, the program becomes eligible to continue.

We can now recognize a process from outside. Next we will become the parent that creates one: [Create and Finish a Child →](02-process-lifecycle.md).
