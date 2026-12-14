#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    int value = 42;
    printf("pid=%ld parent=%ld\n", (long)getpid(), (long)getppid());
    printf("value=%d address=%p\n", value, (void *)&value);
    printf("Press Enter to finish.\n");
    (void)getchar();
    printf("value is still %d\n", value);
    return 0;
}
