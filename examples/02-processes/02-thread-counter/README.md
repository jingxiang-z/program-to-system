# Thread Counter

**Type:** Practice. **Status:** Runnable.

Two POSIX threads increment one shared counter under a mutex. Joining both workers lets the main thread print the final value after their work finishes.

Read `main` first: create all workers, join all workers, then print and check the result. `increment` holds the worker loop; `require_success` reports pthread errors. `WORKER_COUNT` and `INCREMENTS_PER_WORKER` name the experiment settings, whose defaults produce 200,000 increments.

## Run and Verify

From this directory on Linux with GCC and Make:

```bash
make
./build/thread-counter
make check
```

Expect exactly `counter=200000`. The result is independent of scheduling order. This is a correctness experiment, not a throughput benchmark; the mutex deliberately serializes access to one variable.

Removing the mutex introduces undefined behavior in C. A correct-looking result from a modified program would not establish safety. No unsafe version is required for the walkthrough.

Read [Compare Processes with Threads](../../../docs/02-processes/05-threads-and-scheduling.md) for the explanation. `make clean` removes generated files.
