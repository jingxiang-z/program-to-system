#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int prepare_signals(void)
{
    /* Establish the child's termination behavior before it can be signaled. */
    struct sigaction action = { .sa_handler = SIG_DFL };
    sigemptyset(&action.sa_mask);
    sigset_t termination;
    sigemptyset(&termination);
    sigaddset(&termination, SIGTERM);
    if (sigaction(SIGTERM, &action, NULL) == -1 ||
        sigaction(SIGCHLD, &action, NULL) == -1 ||
        sigprocmask(SIG_UNBLOCK, &termination, NULL) == -1) {
        perror("signal setup");
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int requested = SIGTERM;
    const char *name = "SIGTERM";
    if (argc == 2 && strcmp(argv[1], "kill") == 0) {
        requested = SIGKILL;
        name = "SIGKILL";
    } else if (argc != 1) {
        fprintf(stderr, "usage: %s [kill]\n", argv[0]);
        return 2;
    }

    if (prepare_signals() == -1)
        return 1;

    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        /* No work to finish: default signal termination is intentional. */
        for (;;)
            pause();
    }

    printf("parent sends %s to child pid=%ld\n", name, (long)child);
    int send_failed = 0;
    if (kill(child, requested) == -1) {
        perror("kill");
        send_failed = 1;
        if (kill(child, SIGKILL) == -1) {
            perror("cleanup kill");
            return 1;
        }
    }

    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    if (waited == -1) {
        perror("waitpid");
        return 1;
    }
    if (!WIFSIGNALED(status)) {
        fprintf(stderr, "child did not terminate by signal\n");
        return 1;
    }
    int number = WTERMSIG(status);
    printf("child pid=%ld signal=%d\n", (long)waited, number);
    printf("child reaped\n");
    return send_failed || number != requested ? 1 : 0;
}
