// rawconsole test

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int main(void) {
    char c;
    int fd1;
    int fd2;

    fd1 = open("console", O_RDONLY);
    if (fd1 < 0) {
        printf("console: open failed\n");
        exit(1);
    }
    printf("Console test start");

    while (1) { // GPT-6 ⑦
        if (read(fd1, &c, 1) != 1)
        break;

        printf("key: %c\n", c);

        if (c == 'q')
        break;
    }

    fd2 = open("rawconsole", O_RDONLY);
    if (fd2 < 0) {
        printf("rawconsole: open failed\n");
        exit(1);
    }
    printf("RawConsole test start");

    while (1) { // GPT-6 ⑦
        if (read(fd2, &c, 1) != 1)
        break;

        printf("key: %c\n", c);

        if (c == 'q')
        break;
    }

    close(fd2);

    while (1) { // GPT-6 ⑦
        if (read(fd1, &c, 1) != 1)
        break;

        printf("key: %c\n", c);

        if (c == 'q')
        break;
    }

    close(fd1);

    printf("\nTest finished\n");
    exit(0);
}