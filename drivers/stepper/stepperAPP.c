#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int fd;
    int angle;
    const char *dev = "/dev/stepper";

    if (argc < 2 || argc > 3) {
        printf("Usage: %s [dev] <angle 0..180>\n", argv[0]);
        return -1;
    }

    if (argc == 3) {
        dev = argv[1];
        angle = atoi(argv[2]);
    } else {
        angle = atoi(argv[1]);
    }

    fd = open(dev, O_RDWR);
    if (fd < 0) {
        printf("open %s failed: %s\n", dev, strerror(errno));
        return -1;
    }

    if (write(fd, &angle, sizeof(angle)) != sizeof(angle)) {
        printf("write angle failed: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}
