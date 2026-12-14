# Compare Processes with Threads

Fork gave our child separate private-write behavior. A pipe let it exchange bytes with the parent. Now consider a different need: two activities updating the same working data inside one program.

We will use threads for that. The comparison will separate the resources a process holds from the execution streams that use them.

## 1. Run Two Workers in One Process

From the launcher directory used in the previous lessons:

```bash
cd ../02-thread-counter
make
./build/thread-counter
```

Or, from the repository root, enter `examples/02-processes/02-thread-counter/` first.

Each of two worker threads increments the same counter 100,000 times. The program prints:

```text
counter=200000
```

Unlike the variable in our fork experiment, the counter is shared by both workers. We will follow how the program creates them, protects their updates, and waits for them to finish.

The constants `WORKER_COUNT` and `INCREMENTS_PER_WORKER` name the two experiment settings. Start reading at `main`: its first loop creates all workers, its second loop joins them, and only then does it print and check the counter. The `increment` function contains each worker's repeated update.

## 2. Give the Workers Shared Data

At the top of `counter.c`, find:

```c
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static unsigned long counter;
```

The file-scope counter starts at zero. Both threads access this same object in the process's address space. The mutex is a synchronization object we will use to protect updates.

A process holds resources such as memory mappings and open files. A **thread** is an execution stream using those resources: it has its own instruction position, registers, stack, and scheduling state. A process starts with at least one thread and can create more.

```text
One process
  shared address space: code, counter, mutex, other data
       ↑                            ↑
  worker 1                     worker 2
  own execution state          own execution state
  own stack                    own stack
```

A thread's stack is its working storage for calls; it is still mapped inside the shared address space. “Its own stack” does not mean other threads are prevented from accessing it through a valid pointer.

This is the main tradeoff. Processes give us separate address spaces and require explicit communication for ordinary data exchange. Threads make shared data directly accessible, so the program must coordinate that access.

## 3. Create the Workers

In `main`, the program creates two workers with:

```c
pthread_create(&workers[i], NULL, increment, NULL)
```

`pthread_create` starts a new thread at the `increment` function and records its thread handle in `workers[i]`. The first `NULL` requests default attributes; the last supplies no argument to the worker. The source wraps the call in `require_success`, which checks its returned error number and reports failure.

This does not create another process, and the worker does not begin again at `main`. It begins in the supplied function while the original thread continues creating workers and preparing to wait. Either thread can run first after creation.

Contrast the two creation patterns we have used:

| Operation | Where new execution begins | Ordinary working memory |
| --- | --- | --- |
| `fork` | After the fork call in the child | Separate private-write behavior |
| `pthread_create` | At the supplied worker function | Shared within the process |

## 4. Protect One Update

Inside `increment`, each iteration performs these operations, with each pthread result checked by `require_success`:

```c
pthread_mutex_lock(&mutex);
++counter;
pthread_mutex_unlock(&mutex);
```

The mutex lets one thread at a time execute this protected update. If both want it, one may wait until the other releases it.

Why is this necessary? An increment involves obtaining a value, changing it, and storing the result. Without synchronization, two workers could interfere. For example, both could read 10 and both attempt to store 11, although they intended two increments.

That interleaving helps explain the risk, but the C rule is stronger: unsynchronized conflicting accesses here create a **data race**, which gives the program undefined behavior. A correct-looking output would not prove the modified program safe. `volatile` does not provide the synchronization needed for this counter.

For this lesson, keep the mutex. Chapter 4 will examine the ordering guarantees and other synchronization choices in more detail.

## 5. Wait for the Threads

After starting the workers, `main` joins each one:

```c
pthread_join(workers[i], NULL)
```

The source checks these results too. Joining waits for a worker to finish. After both joins succeed, neither worker is still updating the counter, and the main thread can read the completed result.

This resembles the responsibility we had after fork: starting work includes deciding how its completion is handled. The APIs differ. `waitpid` collects child-process status; `pthread_join` waits for a joinable thread in this process. A completed joinable thread is not a process zombie.

Run the example's check:

```bash
make check
```

It requires the same result, 200,000. The result should not depend on which worker runs first or how their updates interleave while obeying the mutex.

## 6. Decide Who Gets CPU Time

Two threads do not require two CPUs. On one CPU, the OS can alternate between them. On multiple CPUs, they may execute simultaneously.

**Concurrency** means activities can make progress over overlapping periods. **Parallelism** means they actually execute at the same time. Our two workers can be concurrent in either environment, but the mutex permits only one to update this counter at a time.

The scheduler selects among runnable threads. A running thread is currently executing on a CPU. A runnable thread is eligible but waiting for CPU time. A blocked thread is waiting for a condition, such as input or an unavailable mutex. A wakeup makes work eligible; it does not guarantee immediate execution.

A **context switch** preserves enough execution state to resume one thread later and begins executing another. Switching can follow blocking, as in our pipe read, or preemption, when the OS chooses to run another eligible thread. The process's data does not disappear when its thread loses the CPU.

The two threads can belong to the same process or different processes. Switching between our counter workers keeps the same process address space; switching between the launcher parent and child also changes which process's address space the CPU uses. In both cases, each thread needs its own saved execution state.

More workers therefore do not automatically make a program faster. In this example they all contend for one counter. In other programs, CPU capacity, memory access, or a downstream service may limit progress. A thread waiting for a lock and a thread waiting for CPU time need different explanations.

A server can bound the number of workers and pending requests instead of creating unlimited threads. That gives it a policy when demand exceeds capacity: make the producer wait, reject work, or shed load. A queue adds waiting time; it does not create computing capacity. We will apply this reasoning when the KV server accepts concurrent work.

### Optional: Connect the Model to Linux

Where does the OS keep track of this state? Textbooks often call the kernel's record of a process a **process control block (PCB)**. It organizes information such as identity, scheduling state, saved execution state, and resource references. The term describes a bookkeeping role; implementations can spread that information across several structures.

Linux represents each schedulable thread with a `task_struct`. Each task has its own scheduling state and references to resources; threads in one process share resources such as the address space and open-file table. Saved execution state involves associated architecture-specific structures and the thread's kernel stack as well. The [Linux task definition](https://github.com/torvalds/linux/blob/v6.12/include/linux/sched.h) is an optional source reference; its fields and layout depend on kernel version and configuration. For our experiments, the useful connection is that the kernel retains both the information needed to resume a thread and references to the resources it uses.

## Put the Chapter Together

Our path began with one process waiting for input. We identified its resources, created a child with separate private memory, replaced the child's image, captured its bytes through a pipe, and collected its result. We then explained the protected kernel requests behind that behavior and compared the child with threads sharing one address space.

Explain these relationships in your own words:

- A process can remain alive while none of its instructions is currently executing.
- Fork, exec, and wait each handle a different part of the child lifecycle.
- A pipe connects separate address spaces through a kernel-managed channel.
- Threads share data, but the scheduler does not make unsynchronized updates correct.

These are the chapter's foundation. Use the [references](references.md) for further scheduling and IPC topics, or continue to [Chapter 3: Memory →](../03-memory/index.md) to examine how the memory view we observed is implemented.
