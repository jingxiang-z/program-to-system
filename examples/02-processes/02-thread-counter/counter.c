#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORKER_COUNT = 2, INCREMENTS_PER_WORKER = 100000 };

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static unsigned long counter;

static void require_success(int error, const char *operation)
{
    /* Pthread functions return an error number directly, rather than errno. */
    if (error != 0) {
        fprintf(stderr, "%s: %s\n", operation, strerror(error));
        exit(EXIT_FAILURE);
    }
}

static void *increment(void *unused)
{
    (void)unused;
    for (unsigned int i = 0; i < INCREMENTS_PER_WORKER; ++i) {
        require_success(pthread_mutex_lock(&mutex), "pthread_mutex_lock");
        ++counter;
        require_success(pthread_mutex_unlock(&mutex), "pthread_mutex_unlock");
    }
    return NULL;
}

int main(void)
{
    pthread_t workers[WORKER_COUNT];

    /* Start all workers before waiting for any of them. */
    for (size_t i = 0; i < WORKER_COUNT; ++i)
        require_success(pthread_create(&workers[i], NULL, increment, NULL),
                        "pthread_create");
    /* Wait until no worker can change the counter. */
    for (size_t i = 0; i < WORKER_COUNT; ++i)
        require_success(pthread_join(workers[i], NULL), "pthread_join");

    printf("counter=%lu\n", counter);
    require_success(pthread_mutex_destroy(&mutex), "pthread_mutex_destroy");
    return counter == (unsigned long)WORKER_COUNT * INCREMENTS_PER_WORKER ? EXIT_SUCCESS : EXIT_FAILURE;
}
