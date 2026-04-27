/* test_chardev.c – ECE 373 Assignment 3: ioctl test for ece373_chardev
 * Usage: ./test_chardev <value>
 *   Writes <value> via ioctl, reads it back, prints result.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>

#define DEVICE "/dev/ece373_chardev"

#define ECE373_MAGIC    'k'
#define ECE373_IOCREAD  _IOR(ECE373_MAGIC, 1, int)
#define ECE373_IOCWRITE _IOW(ECE373_MAGIC, 2, int)

int main(int argc, char *argv[])
{
    int fd, val, readback;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <value>\n", argv[0]);
        return EXIT_FAILURE;
    }

    val = atoi(argv[1]);

    printf("=== ECE 373 Assignment 3 – ioctl Test ===\n");

    fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "open(%s): %s\n", DEVICE, strerror(errno));
        return EXIT_FAILURE;
    }
    printf("Opened %s (fd=%d)\n", DEVICE, fd);

    /* Write value via ioctl */
    if (ioctl(fd, ECE373_IOCWRITE, &val) < 0) {
        fprintf(stderr, "ioctl ECE373_IOCWRITE: %s\n", strerror(errno));
        close(fd);
        return EXIT_FAILURE;
    }
    printf("ioctl write: sent value    = %d\n", val);

    /* Read back via ioctl */
    if (ioctl(fd, ECE373_IOCREAD, &readback) < 0) {
        fprintf(stderr, "ioctl ECE373_IOCREAD: %s\n", strerror(errno));
        close(fd);
        return EXIT_FAILURE;
    }
    printf("ioctl read:  received value = %d\n", readback);

    close(fd);
    return EXIT_SUCCESS;
}
