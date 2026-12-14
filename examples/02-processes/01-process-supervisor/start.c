#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int report_status(pid_t child, int status)
{
    if (WIFEXITED(status)) {
        int code = WEXITSTATUS(status);
        fprintf(stderr, "child pid=%ld exit=%d\n", (long)child, code);
        return code;
    }
    if (WIFSIGNALED(status)) {
        int number = WTERMSIG(status);
        fprintf(stderr, "child pid=%ld signal=%d\n", (long)child, number);
        return 128 + number;
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s command [argument ...]\n", argv[0]);
        return 2;
    }

    int value = 10;
    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        ++value;
        fprintf(stderr, "child pid=%ld value=%d\n", (long)getpid(), value);
        execvp(argv[1], &argv[1]);
        perror("execvp");
        _exit(127);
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
    fprintf(stderr, "parent value=%d\n", value);
    return report_status(child, status);
}
