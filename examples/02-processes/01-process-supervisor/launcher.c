#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int write_all(int fd, const char *buffer, size_t length)
{
    while (length > 0) {
        ssize_t n = write(fd, buffer, length);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        buffer += n;
        length -= (size_t)n;
    }
    return 0;
}

static _Noreturn void run_child(int channel[2], char **command,
                               const struct sigaction *previous)
{
    close(channel[0]);
    if (sigaction(SIGPIPE, previous, NULL) == -1 ||
        dup2(channel[1], STDOUT_FILENO) == -1) {
        perror("child setup");
        _exit(127);
    }
    close(channel[1]);
    execvp(command[0], command);
    perror("execvp");
    _exit(127);
}

/* Drain the pipe even if forwarding to stdout fails. */
static int forward_output(int read_fd, pid_t child)
{
    int io_failed = 0;
    char buffer[4096];
    for (;;) {
        ssize_t n = read(read_fd, buffer, sizeof(buffer));
        if (n == 0)
            break;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("read");
            io_failed = 1;
            /* The child is still ours and has not been reaped. */
            if (kill(child, SIGKILL) == -1 && errno != ESRCH)
                perror("kill");
            break;
        }
        if (!io_failed && write_all(STDOUT_FILENO, buffer, (size_t)n) == -1) {
            perror("write");
            io_failed = 1;
            /* Discard subsequent output so a finite child can finish. */
        }
    }
    close(read_fd);

    return io_failed;
}

static int collect_child(pid_t child)
{
    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    if (waited == -1) {
        perror("waitpid");
        return 1;
    }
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

    /* Let the parent detect output failure and still collect its child. */
    struct sigaction ignore = { .sa_handler = SIG_IGN }, previous;
    sigemptyset(&ignore.sa_mask);
    if (sigaction(SIGPIPE, &ignore, &previous) == -1) {
        perror("sigaction");
        return 1;
    }

    int channel[2];
    if (pipe2(channel, O_CLOEXEC) == -1) {
        perror("pipe2");
        return 1;
    }
    pid_t child = fork();
    if (child == -1) {
        perror("fork");
        close(channel[0]);
        close(channel[1]);
        return 1;
    }
    if (child == 0)
        run_child(channel, &argv[1], &previous);

    /* Parent: drain output before collecting the child's status. */
    close(channel[1]);
    int io_failed = forward_output(channel[0], child);
    int child_result = collect_child(child);
    return io_failed ? 1 : child_result;
}
