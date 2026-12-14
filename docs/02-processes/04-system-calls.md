# Ask the Operating System

Our launcher creates a child, changes its output connection, and reads a pipe. These operations involve resources shared across programs. What stops an ordinary program from changing another program's resources directly?

The answer is a protection boundary. Applications request controlled services from the operating system rather than manipulate all of the machine's resources themselves.

## 1. Separate Calculation from Resource Management

Recall the addition in Chapter 1:

```c
return a + b + bias;
```

The CPU can execute the generated arithmetic instructions using values available to the program. It does not need the OS to perform each addition.

Now compare a call from our launcher:

```c
ssize_t n = read(read_fd, buffer, sizeof(buffer));
```

This is the read inside `forward_output`; `read_fd` is the pipe's read descriptor. The pipe is a kernel-managed object. The kernel knows which processes have it open, where its bytes are buffered, and who is waiting. Our program asks the kernel to transfer available bytes into a buffer it can use.

This kind of request is a **system call**. The application supplies arguments, enters a designated kernel entry path, and receives a result. The kernel checks whether the descriptor and requested access are valid and handles the operation according to the object's rules. A buffer pointer is an argument to validate, not unrestricted permission to access arbitrary memory.

## 2. Connect the Request to a C Function

We write `read` as a C function call, but there are two steps to keep distinct:

```text
Application calls the C library's read function
    → library requests the kernel's read service
    → kernel performs or waits for the operation
    → result returns to the application
```

The library arranges the arguments using the platform's system-call convention and executes the controlled entry instruction. This convention is different from the ordinary function-call ABI we used in Chapter 1. The architecture and OS define the details; application code can use the library interface without writing assembly.

Entering the kernel changes the privilege under which instructions execute. The kernel can manipulate protected resources, but it must enforce the requesting program's authority. Returning from the call resumes ordinary application execution.

The calling thread now executes kernel code on behalf of its application. Entering the kernel does not by itself switch to another thread. This controlled entry is sometimes described as “trapping into the kernel”; the entry instruction depends on the architecture and OS. Keep the privilege change separate from the scheduler's decision about which thread runs.

Our program uses the same pattern for process creation, image replacement, descriptor operations, and waiting. Some library interfaces map to a differently named kernel entry; the source API and kernel interface are related layers.

## 3. See What Blocking Means

Suppose the parent reaches `read` before echo has written anything. The pipe is empty, but a writer is still open. What should happen?

For this blocking descriptor, the kernel can put the parent to sleep until the condition changes. The scheduler can run the child or other eligible work. When bytes arrive, the parent becomes eligible to resume, eventually returns from `read`, and continues its loop.

Compare that with a read when bytes are already available. The same parent thread can enter the kernel, obtain bytes, and return without the CPU running a different thread in between.

**A system call crosses a protection boundary. A context switch changes the thread executing on a CPU.** Blocking can connect the two events, but one does not imply the other every time.

Follow these two possible paths on one CPU:

```text
Bytes available:
  parent: user code → kernel handles read → user code
          same thread throughout; no context switch required

Empty pipe with a writer still open:
  parent: user code → kernel waits for pipe data
                              ↓ context switch
  child:                 runs and can write
```

When data arrives, the parent becomes runnable. It must be scheduled again before it can finish the read and return to user code. The child may also already be running on another CPU; blocking the parent does not require choosing the child next.

This also explains the first lesson: our process could wait for terminal input while retaining its variable. It was blocked, not terminated.

### Observe the Parent Waiting

Predict the parent's state if the child keeps stdout open but delays writing. Continue in the launcher directory and run this block in an interactive shell:

```bash
./build/launcher /bin/sh -c 'sleep 5; printf "hello\n"' &
launcher_pid=$!
ps -o pid,ppid,stat,comm -p "$launcher_pid"
wait "$launcher_pid"
echo $?
```

`&` starts the launcher in the background, and `$!` gives the shell the launcher's PID. The child shell keeps its output connection open while `sleep` delays the write. During that interval, `ps` should commonly show `S` for the launcher: its thread is sleeping. If you catch startup in another state, repeat the `ps` command before the child finishes. If the five-second window has passed, rerun the block.

After the delay, expect `hello`, the launcher's `child pid=... exit=0` report, and a final `0` from `echo $?`. Here the shell's `wait` collects the launcher, while the launcher itself collects its child. PIDs and shell job notifications vary. The delay gives us an inspection window; it is not a timing benchmark.

The `S` state establishes that the launcher is sleeping, but does not identify the exact system call. Connect the observation to `forward_output`: with no bytes and an open writer, the parent waits in `read` before it can reach `collect_child`. The optional trace below can show the requests themselves.

## 4. Interpret the Result

For our pipe read:

| Result | Meaning | What the launcher does |
| --- | --- | --- |
| Greater than zero | That many bytes were read | Forwards those bytes and continues |
| Zero | EOF | Finishes reading and waits for the child |
| `-1` with `EINTR` | The call was interrupted | Retries the read |
| Another error | The read failed | Reports failure and follows its cleanup path |

`errno` records the error associated with a failed call. The program checks it after failure. Different interfaces have different retry and interruption rules, so this is a pattern to understand, not a rule to apply blindly to every function.

A short positive result is progress, not an error. There may be fewer available bytes than the buffer can hold. Similarly, output code must advance by the bytes actually written. The loops in `launcher.c` make those contracts visible.

## 5. Optional: Observe the Kernel Requests

If `strace` is installed and tracing is permitted, continue in the same directory and run:

```bash
strace -f -e 'trace=%process,%desc' ./build/launcher /bin/echo hello
```

`-f` follows the child. `%process` selects process-lifecycle calls, and `%desc` selects descriptor operations, including both `dup2` and `dup3` where available. Look for process creation, `execve`, output writes, pipe reads, descriptor closes, and collection of status. There will also be activity from loading and starting the programs.

Libc may implement `fork` through `clone`, `dup2` through `dup3`, and `waitpid` through `wait4`. These names can therefore differ from the calls in our source. Exact output depends on architecture, libc, and kernel. The lifecycle and data path are what we are checking. Tracing changes execution cost, so this command is an observation tool rather than a performance benchmark.

You can complete the lesson without tracing: identify those same requests in the source and follow what each one returns.

## Check Your Understanding

When the parent blocks in `read`, what remains, and what changes?

The process keeps its identity, address space, and open descriptors. Its thread stops executing while it waits, allowing the CPU to execute another eligible thread. When input is available, it can continue.

So far, our parent and child have separate address spaces. What if two activities need direct access to the same variables? Next: [Compare Processes with Threads →](05-threads-and-scheduling.md).
