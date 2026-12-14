# References

The five lessons follow a process from observation through creation, communication, and completion, then compare it with threads. Use the references below when you want to inspect a particular contract. The further-reading topics can wait until that path makes sense.

| Question | Reference |
| --- | --- |
| Which process attributes does creation inherit? | [POSIX fork](https://pubs.opengroup.org/onlinepubs/9799919799/functions/fork.html) and [Linux fork](https://man7.org/linux/man-pages/man2/fork.2.html) |
| What survives image replacement? | [execve](https://man7.org/linux/man-pages/man2/execve.2.html) |
| How are exit and signal status decoded? | [wait](https://man7.org/linux/man-pages/man2/wait.2.html) |
| What do memory-map permissions mean? | [proc_pid_maps](https://man7.org/linux/man-pages/man5/proc_pid_maps.5.html) and [mmap](https://man7.org/linux/man-pages/man2/mmap.2.html) |
| What state do threads share? | [pthreads](https://man7.org/linux/man-pages/man7/pthreads.7.html) |
| How does Linux allocate CPU service? | [sched](https://man7.org/linux/man-pages/man7/sched.7.html), [EEVDF](https://docs.kernel.org/scheduler/sched-eevdf.html), and [cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html) |
| How does protected kernel entry work? | [Linux entry/exit handling](https://docs.kernel.org/core-api/entry.html) and [syscall](https://man7.org/linux/man-pages/man2/syscall.2.html) |
| Why can clock queries avoid a syscall? | [vDSO](https://man7.org/linux/man-pages/man7/vdso.7.html) |
| How do pipes and local sockets behave? | [pipe](https://man7.org/linux/man-pages/man7/pipe.7.html) and [unix](https://man7.org/linux/man-pages/man7/unix.7.html) |
| Which operations are safe in signal handlers? | [signal-safety](https://man7.org/linux/man-pages/man7/signal-safety.7.html) |
| How do shared storage and wakeups differ? | [shm_overview](https://man7.org/linux/man-pages/man7/shm_overview.7.html), [futex](https://man7.org/linux/man-pages/man2/futex.2.html), and [eventfd](https://man7.org/linux/man-pages/man2/eventfd.2.html) |
| What do message queues preserve? | [mq_overview](https://man7.org/linux/man-pages/man7/mq_overview.7.html) |
| How can a supervisor avoid stale PID references? | [pidfd_open](https://man7.org/linux/man-pages/man2/pidfd_open.2.html) and [PID namespaces](https://man7.org/linux/man-pages/man7/pid_namespaces.7.html) |
| How do readiness and completion interfaces differ? | [epoll](https://man7.org/linux/man-pages/man7/epoll.7.html), [io_uring](https://man7.org/linux/man-pages/man7/io_uring.7.html), and [liburing](https://github.com/axboe/liburing) |
| Which copy can a file-transfer path avoid? | [sendfile](https://man7.org/linux/man-pages/man2/sendfile.2.html) and [kernel splice documentation](https://docs.kernel.org/filesystems/splice.html) |
| How do processes share GPU allocations? | [CUDA IPC guide](https://docs.nvidia.com/cuda/cuda-programming-guide/04-special-topics/inter-process-communication.html) |

## Further Reading

### Process Identity and Launch Boundaries

A numeric PID can be reused. Linux pidfds let a supervisor refer to a particular process instance. PID namespaces also change the identifiers visible from different environments. These details matter when extending the launcher into a long-running supervisor; they are not needed to follow the parent-child relationship in the lessons.

After a multithreaded process forks, only the calling thread remains in the child. Inherited memory can contain locks held by vanished threads, so the child must restrict its work before exec to async-signal-safe operations. Read the fork contract before adapting the teaching programs to a threaded service, and consider an appropriate spawning API.

### Scheduling Policy and Placement

Once runnable versus blocked behavior is clear, read about Linux scheduling policy, EEVDF, CPU affinity, and cgroup limits. Affinity restricts where a thread may run; it does not reserve a CPU. Effective capacity also depends on quota, competing work, and hardware topology. Measure the bottleneck before adding workers.

### Other Communication Contracts

Pipes provide ordered bytes. Unix sockets can provide bidirectional streams or records and can pass descriptor references. Signals provide notification or process control; standard signals may coalesce. Shared memory provides common storage, which still needs synchronization and a protocol for buffer ownership. POSIX message queues provide bounded prioritized records. Choose the required behavior before comparing performance.

### Readiness, Completion, and Copy Avoidance

Epoll reports readiness; applications still perform I/O and handle partial progress. Io_uring uses submission and completion queues, adding explicit request and buffer lifetimes. The vDSO lets selected queries complete in user space. These mechanisms change different parts of the path and do not imply a universal performance improvement.

When evaluating “zero-copy,” name the copy avoided. Shared memory or file-transfer paths can remove particular transfers through application buffers while retaining synchronization, cache traffic, and device work. CUDA IPC extends sharing to supported device allocations through handles and explicit lifetime rules. None of these mechanisms is required for the chapter's examples.

## About the Platform

The runnable examples use Linux, a C11 compiler, Make, and POSIX threads. The launcher uses Linux `pipe2` with close-on-exec flags. `/proc`, pidfds, epoll, io_uring, futex, and eventfd are Linux interfaces.

Exact trace names, scheduler behavior, CPU availability, and performance depend on kernel, libc, topology, cgroup limits, and permissions. Optional tracing and advanced IPC/GPU topics are separate from the required checks. No fixed latency or speedup is required for a successful walkthrough.
