#include <err.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int writeall(const char *buf, ssize_t n) {
  ssize_t w = 0;
  while (w < n) {
    ssize_t r = write(1, buf + w, n - w);
    if (r == -1)
      return -1;
    w += r;
  }
  return 0;
}

static int isdir(int fd) {
  struct stat st;
  return fstat(fd, &st) == 0 && S_ISDIR(st.st_mode);
}

static int cat(int fd, const char *name) {
  if (isdir(fd)) {
    warnx("%s: Is a directory", name);
    return 1;
  }
  char buf[65536];
  ssize_t n;
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    if (writeall(buf, n) == -1) {
      warn("write");
      return 1;
    }
  }
  if (n == -1) {
    warn("%s", name);
    return 1;
  }
  return 0;
}

int main(int argc, char *argv[]) {
  int exit_status = 0;
  if (argc == 1) {
    exit_status = cat(0, "stdin");
  } else {
    for (int i = 1; i < argc; i++) {
      if (argv[i][0] == '-' && argv[i][1] == '\0') {
        exit_status |= cat(0, "stdin");
      } else {
        int fd = open(argv[i], O_RDONLY);
        if (fd == -1) {
          warn("%s", argv[i]);
          exit_status = 1;
          continue;
        }
        exit_status |= cat(fd, argv[i]);
        close(fd);
      }
    }
  }
  return exit_status;
}
