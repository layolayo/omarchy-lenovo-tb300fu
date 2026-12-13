#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    if (fork() > 0) return 0;
    setsid();
    if (fork() > 0) return 0;
    int fd = open("/dev/null", O_RDWR);
    if (fd >= 0) {
        dup2(fd, 0);
        dup2(fd, 1);
        dup2(fd, 2);
    }
    for (int i = 3; i < 64; i++) close(i);
    execvp(argv[1], &argv[1]);
    return 127;
}
