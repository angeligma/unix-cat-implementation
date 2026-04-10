#include <err.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    int exit_status = 0;
    char buf[65536];
    ssize_t n;

    if (argc == 1) {
        while ((n = read(0, buf, sizeof(buf))) > 0) {
            write(1, buf, n);
        }
    } else {
        for (int i = 1; i < argc; i++) {
            if (argv[i][0] == '-' && argv[i][1] == '\0') {
                while ((n = read(0, buf, sizeof(buf))) > 0) {
                    write(1, buf, n);
                }
            } else {
                int fd = open(argv[i], O_RDONLY);
                if (fd == -1) {
                    warn("%s", argv[i]);
                    exit_status = 1;
                } else {
                    while ((n = read(fd, buf, sizeof(buf))) > 0) {
                        write(1, buf, n);
                    }
                    close(fd);
                }
            }
        }
    }

    return exit_status;
}
