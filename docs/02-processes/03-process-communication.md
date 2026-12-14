# Collect the Child's Output

Our parent can start echo and collect its exit code. But `hello` still goes straight to the terminal. What if the parent needs to read those bytes itself—for example, to collect a worker's logs?

We will add one connection between parent and child: a pipe. This is the third stage, `launcher.c`, in the same directory.

Start reading at `main`: it creates the pipe and forks, sends the child into `run_child`, then has the parent call `forward_output` before `collect_child`. These helpers keep each part of the lifecycle together. `run_child` either replaces the child's program or exits; it never returns to the parent's path.

## 1. Run the Extended Program

Continue in `examples/02-processes/01-process-supervisor/`:

```bash
./build/launcher /bin/echo hello
```

You should see:

```text
hello
child pid=12346 exit=0
```

The private-variable diagnostics from `start.c` are gone so we can focus on output. The visible result resembles running echo directly, but the path is different:

```text
Before: child → terminal
Now:    child → pipe → parent → terminal
```

The child writes `hello` into a pipe. The parent reads those bytes and writes them to its own output. To understand how, we first need names for the input and output connections.

## 2. Give Each Connection a Handle

A **file descriptor** is a small integer a process uses to refer to an open resource. Despite the name, that resource can be a file, terminal, pipe, or socket.

Programs conventionally begin with these descriptors:

| Descriptor | Name | Usual use |
| --- | --- | --- |
| 0 | Standard input | Read input |
| 1 | Standard output | Write the main result |
| 2 | Standard error | Write diagnostics |

Echo normally writes to descriptor 1. In an ordinary terminal launch, that descriptor refers to the terminal. We will change what descriptor 1 refers to in the child, so echo can keep writing normally without knowing about our launcher.

The descriptor number belongs to a process's table of handles. The underlying object is managed by the kernel. Several descriptors, including descriptors in different processes, can refer to the same object.

## 3. Create the Pipe Before Forking

Near the beginning of `launcher.c`, find:

```c
int channel[2];
pipe2(channel, O_CLOEXEC);
pid_t child = fork();
```

The full source checks both calls for failure. Linux `pipe2` creates a pipe and fills the array with two descriptors: `channel[0]` reads bytes, and `channel[1]` writes them. A pipe carries data in one direction.

The pipe is created before fork so both parent and child inherit references to its ends:

```text
Parent descriptor table       Child descriptor table
  channel[0] ────────┐      ┌──── channel[0]
                     ↓      ↓
                    pipe read end
                    pipe write end
                     ↑      ↑
  channel[1] ────────┘      └──── channel[1]
```

This is a useful contrast with `value` in the last lesson. Each process has its own descriptor table entries, but those entries refer to a common kernel pipe. Fork's resource inheritance is more specific than “everything is copied” or “everything is shared.”

The requirement is access to the pipe descriptors, rather than a particular parent-child relationship. Creating the pipe before fork is our way of giving both processes access. A parent could instead give opposite ends to two children, as in a shell pipeline. Descriptors can also be passed between processes through a Unix domain socket.

`O_CLOEXEC` marks the original descriptors to close on successful exec. It helps prevent accidental inheritance into the new program. We will deliberately preserve the output connection under its standard descriptor number.

## 4. Redirect Only the Child's Output

The child branch calls `run_child`, passing the pipe descriptors and `&argv[1]` as the command's argument list. Inside that helper, focus on:

```c
close(channel[0]);
dup2(channel[1], STDOUT_FILENO);
close(channel[1]);
execvp(command[0], command);
```

`STDOUT_FILENO` names descriptor 1. `dup2` makes that descriptor refer to the pipe's write end, replacing its previous terminal connection. For the distinct descriptors in this example, the new descriptor 1 remains open across exec. The child then closes the original write descriptor because descriptor 1 now provides the connection it needs.

After exec, echo writes to its usual stdout. The bytes enter the pipe. The parent still has its own stdout connected to the terminal: changing the child's descriptor table did not redirect the parent's output.

The parent closes its copy of `channel[1]`. It only needs the read end. Closing unused ends is part of the communication protocol, as we will see shortly.

## 5. Read Bytes Before Waiting

Find the parent's read loop in `forward_output`. Its `read_fd` parameter is the pipe's read descriptor, passed as `channel[0]` from `main`:

```c
ssize_t n = read(read_fd, buffer, sizeof(buffer));
```

`read` asks for up to the buffer's capacity and reports how many bytes were actually obtained. A positive result means those bytes are available. Zero means end-of-file, or **EOF**. A negative result reports an error; the complete program handles these outcomes separately.

The parent passes each received chunk to `write_all`, which forwards it to stdout. That helper keeps track of progress because a write can transfer fewer bytes than requested. The parent repeats until the pipe reaches EOF and closes its read end. Back in `main`, it calls `collect_child` to wait and report the child's status with the same logic as before. Even if forwarding fails, the parent still collects the child; an I/O failure makes the launcher return 1.

The read runs in a loop because one call may receive only part of the output. Our buffer holds 4,096 bytes, and the child can produce more than that or produce smaller chunks at different times. Each iteration consumes another chunk; if no bytes are available yet, the blocking read waits inside that iteration. EOF ends the loop.

A pipe is a **byte stream**. If the child writes `A` and then `B`, the parent might read `AB` at once or read the bytes separately. One write does not imply one matching read. An application exchanging structured messages must define how bytes form records, such as a length followed by that many payload bytes.

## 6. When Does Reading Finish?

An empty pipe does not necessarily mean finished. Suppose the child writes `hello`, does some more work, and later writes `world`. After the parent reads `hello`, the pipe can be empty even though more output will arrive.

Our pipe uses blocking reads. The kernel distinguishes these cases:

| Buffered bytes | Any write reference still open? | What `read` does |
| --- | --- | --- |
| Some | Either | Returns a positive number of bytes |
| None | Yes | Waits for bytes or for all writers to close |
| None | No | Returns 0, meaning EOF |

A read can also fail and return `-1`; that is handled by the error path in the source. Blocking means the call has not returned yet. It does not return a special value meaning “still waiting.”

Now follow the descriptors in our example. After redirection, the child keeps its write connection through stdout, even though it closed the original `channel[1]`. The parent closes its own write reference early. When echo exits, its stdout closes too. Once the parent consumes the remaining bytes, no writer remains and its next read returns EOF.

What if the parent forgot to close its write descriptor? The child could exit and the parent could consume every byte, but the kernel would still see the parent's open write reference. The kernel cannot know that the parent never intends to write. The parent could then wait forever for a connection it forgot it owns to close.

**Pipe completion and process completion are independent.** EOF means the channel has no buffered bytes or remaining writers; it does not prove the child exited. A child can close stdout and keep running. Conversely, a child can exit while a descendant retains its stdout connection, keeping the pipe open. Our starter assumes commands do not leave descendants holding the output channel.

Use `read` to consume the channel and `waitpid` to collect the child's termination result. Neither substitutes for the other.

## 7. What Happens When the Pipe Fills?

The pipe has finite buffering. Imagine, just for illustration, that it holds ten bytes and the child wants to write twenty. Once it fills, the child's blocking write must wait for the parent to remove bytes before it can continue.

This makes the order of operations important. If the parent waited for child termination before reading, the two could become stuck:

```text
Child:  cannot finish writing until the parent reads
Parent: will not read until the child finishes
```

Our parent instead reads and forwards output until EOF, then calls `waitpid`. Draining the pipe lets a finite child continue writing and finish. Its termination status remains available for the later wait.

The full pipe slowing the producer is **backpressure**: a slow consumer limits how quickly a producer can advance instead of permitting unlimited buffering. Backpressure becomes a deadlock when the program's ordering prevents the consumer from making progress, as in the waiting-before-reading mistake above.

Run the checks:

```bash
make check
```

They include a child producing one MiB of data, which helps detect waiting-before-reading mistakes. A tiny `hello` can fit in the buffer and finish even with incorrect ordering. The checks also verify normal exit, signal termination, and output-error handling.

## 8. Place Pipes Among Other IPC Mechanisms

We have used a pipe as one form of **inter-process communication**, or IPC. It deliberately connects processes whose ordinary working memory is separate. Other mechanisms provide different communication contracts:

| Mechanism | What it provides | When it fits |
| --- | --- | --- |
| Anonymous pipe | A one-way byte stream through descriptors | Capturing child output or connecting commands |
| Named pipe / FIFO | A pipe accessed through a filesystem name | Separately started processes opening a known channel |
| Unix domain socket | Local communication, with stream or message semantics depending on type | A two-way conversation with a local service |
| Shared memory | Common backing storage mapped into multiple processes | Sharing buffers, with explicit synchronization and ownership |
| Signal | Notification or process control | The termination request from Lesson 2 |

A Unix stream socket, like our pipe, needs an application rule for turning bytes into messages. Shared memory makes data directly accessible but does not establish when it is ready to read or safe to overwrite. These choices deserve their own experiments later; the pipe is enough to establish descriptor ownership, stream reading, EOF, and backpressure here. See the [references](references.md) for their detailed contracts.

## Check Your Understanding

Why does closing the parent's write descriptor matter even though the parent never writes to it?

EOF depends on open references, not on whether a process intends to write. The reader needs every writer reference to disappear before an empty pipe means completion.

Does EOF prove that the child has terminated? No. It describes the pipe, while `waitpid` collects the child's termination status. That is why the parent needs both operations.

We now have two isolated programs exchanging bytes through a shared kernel object. Next we will explain how our C code asks the OS to create and operate that object: [Ask the Operating System →](04-system-calls.md).
