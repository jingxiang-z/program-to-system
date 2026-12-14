# Create and Finish a Child

We have observed a program that our shell started. How can a C program start another program and find out how it finished?

We will use `start.c`, the second stage in the same example directory. It accepts a command, creates a child, runs that command in the child, and waits for its result.

## 1. Run the Parent Program

Continue in `examples/02-processes/01-process-supervisor/`:

```bash
./build/start /bin/echo hello
```

Your output should have this shape:

```text
child pid=12346 value=11
hello
parent value=10
child pid=12346 exit=0
```

The PID will differ. The child's messages precede the parent's final report in an ordinary terminal run. Tools capturing stdout and stderr separately can display them differently.

`/bin/echo hello` is the command we want to run. The other lines come from `start.c`. We will follow those lines in order. Keep the file open beside this lesson; the excerpts below show its important parts without repeating every error check.

## 2. Create the Child with fork

Before creating a child, the program defines one local variable:

```c
int value = 10;
pid_t child = fork();
```

`fork` asks the OS to create a child process. On success, both processes continue immediately after this call, but they receive different return values:

| Where the call returns | Value of `child` |
| --- | --- |
| Parent | The new child's PID |
| Child | Zero |

If the call returns `-1`, creation failed and there is no child. The full program checks for this before proceeding.

The return value lets the same executable take two paths:

```c
if (child == 0) {
    /* Only the child takes this path. */
}
/* The parent continues to the waiting code. */
```

The child does not restart at `main`. It continues from the fork point with inherited state. The OS may run either process first, so the parent must not assume the child has already finished its setup.

## 3. Follow the Two Copies of value

The child increments and prints its variable:

```c
++value;
fprintf(stderr, "child pid=%ld value=%d\n", (long)getpid(), value);
```

It prints 11. After the child finishes, the parent prints its own `value`, which is still 10.

At the fork point, the child's ordinary memory has the same contents as the parent's. From then on, these private writes belong to separate address spaces:

```text
Before fork:       value = 10
                       │
                 ┌─────┴─────┐
After fork:   parent        child
              value = 10    value = 10
                                │ increment
              value = 10    value = 11
```

Waiting for the child does not copy its new value back into the parent. We need explicit communication for that, which is the subject of the next lesson.

Linux usually implements this with **copy-on-write**. It can initially let private mappings use the same physical pages. A write that needs private backing triggers a page fault, and the kernel arranges the private writable storage. This preserves separate-process behavior without eagerly copying every byte at fork time.

Here a page fault is part of valid execution. An invalid memory access can also cause a fault, but the kernel handles it differently. “Page fault” names a mechanism, not automatically a programming error. The important fact for this experiment is that private writes stay private.

Not every inherited resource is independent. For example, parent and child can hold descriptors referring to the same open kernel object. We will use exactly that sharing to create a pipe.

## 4. Replace the Child's Program with exec

After printing its variable, the child runs:

```c
execvp(argv[1], &argv[1]);
perror("execvp");
_exit(127);
```

For our command, the launcher's arguments begin with its own name, followed by `/bin/echo` and `hello`. `argv[1]` selects `/bin/echo`; `&argv[1]` passes the requested command's argument list.

A successful `execvp` replaces the child's program image with the requested program. The child's PID stays the same, but its old code, stack, and other ordinary memory mappings are replaced. Its old `value` variable no longer belongs to the new program. The loader and startup path from Chapter 1 now prepare `echo` to execute.

That is where `hello` comes from. The child is now running the echo program.

Successful exec does not return to the following C statement. Those last two lines are the failure path: `perror` reports why execution failed, and `_exit(127)` ends the child. This program uses 127 as its launch-failure convention. `_exit` avoids running inherited C cleanup or flushing copied parent output buffers.

**Fork creates the process; exec changes the program it runs.** Separating the operations gives the child an opportunity to arrange resources before starting the new program. We will redirect its output in that interval next.

## 5. Wait for the Child's Result

While the child runs, the parent reaches:

```c
waited = waitpid(child, &status, 0);
```

This asks for the result of that particular child and waits if it has not finished. The full source retries if the wait is interrupted. Waiting does not make the parent consume a CPU continuously; it can sleep until there is a result to collect.

The returned `status` is encoded information. The parent passes it to the `report_status` helper. When `WIFEXITED(status)` is true, `WEXITSTATUS(status)` gives the normal exit code. That is how the parent reports `exit=0` after echo finishes.

Change the requested program to a shell that returns 7:

```bash
./build/start /bin/sh -c 'exit 7'
echo $?
```

There is no `hello` this time. The child still prints its diagnostic before exec; the parent still has `value=10`, but now reports `exit=7`. The `start` program returns the same code, so your shell prints 7. This connects the exit status from Chapter 1 to the parent that receives it.

A child can also terminate because of a signal. Run:

```bash
./build/start /bin/sh -c 'kill -TERM $$'
echo $?
```

The quotes ensure `$$` is expanded by the child shell, so it sends `SIGTERM` to itself. On Linux, the parent reports `signal=15`. Our program returns 143 using its `128 + signal` convention. It uses `WIFSIGNALED` and `WTERMSIG` to distinguish this from a normal exit. A program can also deliberately exit 143, so the decoded report carries information the number alone cannot.

## 6. Understand Why Collection Matters

Termination stops the child, but its parent may still need the result. The kernel retains a completion record until it is collected. A terminated child with an uncollected record is called a **zombie**. It does not keep executing user code; the retained record is what remains.

`waitpid` both obtains the result and allows that record to be reclaimed. Reading the child's output, if any, is not a substitute for waiting.

An **orphan** is different: it is a live child whose parent has exited. Linux reparents children to an appropriate reaper, potentially a configured subreaper or namespace init process. Losing a parent and finishing without collection are separate events.

Our simple programs fork while single-threaded. Forking from a multithreaded program has additional restrictions because only the calling thread survives in the child, while inherited memory may still contain locks held by other threads. The [references](references.md) explain that boundary when you need to launch programs from a threaded application.

## 7. Put the Process Lifecycle Together

We have followed individual calls. Now connect them into the life of one child process:

```text
fork → Runnable → Running → Terminated → Reaped
                              (zombie)     ↑
                                        waitpid

While alive:
  Running → Runnable                 when preempted
  Running → Blocked → Runnable        when waiting, then awakened
```

This is the simplified lifecycle for the ordinary waitable child in our example. Runnable and running are different: the child may be ready to execute before a CPU is available to execute it. While alive, it can move through these execution states many times.

| Part of the lifecycle | What it means | Where it appears in our example |
| --- | --- | --- |
| Creation | The OS creates the child's identity, address space, and inherited resource references | The parent's `fork` call |
| Runnable | The child is eligible to execute but is waiting for CPU time | After creation or a wakeup, and whenever preempted |
| Running | A CPU is executing the child's instructions | The child increments `value`, calls exec, and runs echo |
| Blocked | Execution is waiting for a condition instead of competing for CPU time | The parent waits in `waitpid` while the child is still alive |
| Terminated, awaiting collection | Execution has ended, but the kernel retains the child's completion record; this is the zombie stage | After echo exits, or after a terminating signal, before the parent's wait collects the result |
| Reaped | The parent has collected the result and the retained completion record can be released | Successful `waitpid` collection of termination status |

**Exec changes the program a process runs; it does not create another process or a separate lifecycle stage.** Our child begins by running `start.c`'s code and then runs echo under the same PID. Its ordinary memory image changes, but it is still the child the parent created and will wait for.

Keep the parent's state separate from the child's. When the parent blocks in `waitpid`, the child may be running or runnable. The parent's wait does not suspend the child. Once the child terminates, the parent can resume and collect its status; if the child has already terminated when the parent calls wait, the result can be collected without that wait.

Our launcher demonstrates the process-management part of a shell: create a child, run an external command in it, and collect the outcome. The optional shutdown extension below adds a parent-initiated termination request. The responsibility remains the same: starting a child includes deciding how its completion will be collected.

## Check Your Understanding

Why does the parent print 10 after the child printed 11, and why does echo still have the same child PID?

Fork creates a child with separate private-write behavior, so its update does not change the parent's variable. Exec then replaces that child's program image while preserving process identity. Finally, waiting collects the child's outcome.

If the parent is blocked waiting for its child, must the child also be blocked? No. Each has its own execution state. The child can run while the parent waits, and its termination makes the parent's completion wait eligible to finish.

## Optional: Ask the Child to Finish

The main lifecycle walkthrough is complete. You can [continue to collecting output](03-process-communication.md) and return to this shutdown extension later.

So far, the child either finished its command or sent a signal to itself. A parent may also need to end work it started. The small `stop.c` extension demonstrates that last part of the lifecycle.

Continue in the same example directory. Predict whether sending a signal also collects the child's completion record, then run:

```bash
make
./build/stop
```

Expected output has this shape:

```text
parent sends SIGTERM to child pid=12346
child pid=12346 signal=15
child reaped
```

This program forks a child with no application work to finish. The child waits using `pause`; the parent sends it a termination request:

```c
kill(child, SIGTERM);
```

Despite its name, `kill` sends a signal. Here, the positive PID returned by fork selects exactly our child. The child uses the default action for `SIGTERM`, which terminates it. The `prepare_signals` helper establishes that disposition and unblocks `SIGTERM` before fork, so this result does not depend on the child completing setup before the parent sends the signal. The child may terminate before reaching `pause`.

Sending the signal and collecting termination are still separate steps. The parent follows the request with `waitpid`, checks `WIFSIGNALED`, and reads `WTERMSIG`, just as before. Only after successfully collecting that result does it print `child reaped`. A successful send alone would not prove the child has finished or release its waitable record.

The demonstration returns 0 when it observes the requested termination and reaps the child. That is the parent's success status; the child itself terminated by signal 15.

### Compare a Shutdown Request with Forced Termination

A program can arrange to handle `SIGTERM`, finish required cleanup, and exit normally. That opportunity makes it useful for graceful shutdown. Sending `SIGTERM` does not guarantee graceful cleanup: our tiny child has no handler, so this run demonstrates its default termination behavior.

Compare it with forced termination:

```bash
./build/stop kill
```

The report now names `SIGKILL` and shows `signal=9` on Linux. `SIGKILL` cannot be caught, blocked, or ignored. The kernel still releases process resources, and the parent still has to wait, but the child cannot run an application cleanup path in response to that signal.

For a server, graceful cleanup might mean stopping new requests and finishing accepted work before exit. A fuller supervisor can request that shutdown, wait for a grace period, and force termination if necessary. This exercise only compares the two signals; it does not implement timeout escalation or signal forwarding.

Run `make check` to verify both signal outcomes alongside the earlier lifecycle checks. The [signal overview](https://man7.org/linux/man-pages/man7/signal.7.html) and [kill manual](https://man7.org/linux/man-pages/man2/kill.2.html) describe the underlying contracts.

We have started another program and collected its result. Next we will collect its bytes too: [Collect the Child's Output →](03-process-communication.md).
