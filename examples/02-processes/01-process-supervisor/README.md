# Process Supervisor

**Type:** Core. **Status:** Runnable launcher; full supervision remains an extension.

The [Chapter 2 lessons](../../../docs/02-processes/index.md) develop this exercise through three stages. Start with `process.c` to observe one process waiting for input. Then follow `start.c` as it forks, replaces the child's image, and collects its status. Finally, `launcher.c` adds a pipe so the parent can capture output. `stop.c` is an optional lifecycle extension: its parent sends a signal to its own child, decodes the termination status, and reaps it. All four programs are single-threaded.

## Run and Verify

Use Linux with GCC, Make, and Python 3 for the checks. Launch from an ordinary shell with standard input, output, and error open. From this directory:

```bash
make
./build/process     # press Enter after inspecting it
./build/start /bin/echo hello
./build/launcher /bin/sh -c 'printf "worker pid=%s\n" "$$"; exit 7'
echo $?
./build/stop         # optional: request termination with SIGTERM
./build/stop kill    # optional: compare SIGKILL
make check
```

The command prints `worker pid=N` on stdout. The parent reports `child pid=N exit=7` on stderr, and `echo $?` prints 7. Matching PIDs demonstrate that exec replaced the child's image without creating another process. Stream display order can vary when stdout and stderr are captured separately.

`make check` verifies the inspection program, private-variable behavior after fork, PID preservation across exec, normal and nonzero exits, signal termination, exec failure, one MiB of captured output, failed output sinks, and parent-initiated SIGTERM/SIGKILL followed by reaping. Each subprocess has a timeout so a pipe deadlock fails the check. `make clean` removes build output.

## Optional: Stop a Child

`./build/stop` creates a child and sends it `SIGTERM`; `./build/stop kill` sends `SIGKILL` instead. Both report the child PID, the decoded termination signal, and `child reaped` after a successful wait. The parent returns 0 when the observed outcome matches the request. Invalid arguments return 2; setup, signaling, or wait failures return 1.

The child has no cleanup work or signal handler. SIGTERM therefore uses its default termination action; the example does not claim to implement graceful application shutdown. SIGKILL forces termination without allowing a handler. The lifecycle lesson explains the difference and why a successful signal send still needs a wait.

There are no sleeps or startup delays: default SIGTERM behavior is established before fork, so the parent can signal its child immediately. This extension controls one direct child; timeout escalation and signal forwarding remain optional supervisor work.

## Read the Resource Lifecycle

Start at `main` in `launcher.c`. Follow `run_child` for redirection and exec, `forward_output` for the parent's read loop, and `collect_child` for waiting and status reporting. `write_all` handles partial writes. Each helper stays in the same source file so the lifecycle and its error paths can be read together.

1. Create a close-on-exec pipe and fork.
2. In the child, redirect stdout to the pipe, close unused ends, and exec the command.
3. In the parent, close the write end and drain output before waiting.
4. Decode and report the child's wait status.

The launcher returns the child's normal exit code, or `128 + signal` for signal termination. Internal I/O errors take precedence and return 1. Usage errors return 2, and child setup or exec failures return 127. These numeric conventions can overlap with application exits; the stderr report distinguishes normal exit from signal termination. It does not distinguish exec failure from a deliberate exit 127 without inspecting the accompanying error message.

On output forwarding failure, the launcher drains and discards subsequent output, then waits. On pipe read failure, it requests direct-child termination before waiting. This keeps cleanup visible without introducing an event loop.

## Observe

If installed and permitted:

```bash
strace -f -e 'trace=%process,%desc' ./build/launcher /bin/echo hello
```

`%process` selects process-lifecycle calls; `%desc` selects descriptor operations, including the available duplication calls. Find process creation, image replacement, pipe writes and reads, and collection of status. Libc may implement `fork` with `clone`, `dup2` with `dup3`, and `waitpid` with `wait4`. Tracing is optional and perturbs performance.

## Extend into a Supervisor

The starter requires a finite command that does not leave descendants holding stdout. It does not forward termination signals, impose a deadline, supervise descendants, sanitize every inherited descriptor, or serve as container init. An externally killed launcher may leave its child running. Use the following as optional design work, rather than capabilities the starter claims to provide:

- Forward a termination request and escalate after a configurable grace period.
- Keep draining output while monitoring both a monotonic deadline and child state.
- Define process-group or descendant ownership before attempting tree-wide shutdown.
- Reap every owned child across cooperative exit, forced termination, and error paths.
- Test a stalled reader, an uncooperative worker, a descendant retaining stdout, and multiple child exits before one notification is handled.

A production supervisor needs an explicit event loop and shutdown protocol. After multithreaded fork, the child path has async-signal-safety restrictions; use a suitable spawning API or redesign that path before reuse in a threaded program.
