#include "io.h"

#include <errno.h>
#include <unistd.h>

int write_all(int fd, const void* buffer, size_t length) {
    const unsigned char* cursor = buffer;
    size_t written = 0;

    while (written < length) {
        ssize_t result = write(fd, cursor + written, length - written);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (result == 0) {
            errno = EIO;
            return -1;
        }
        written += (size_t)result;
    }
    return 0;
}

int read_all(int fd, void* buffer, size_t length) {
    unsigned char* cursor = buffer;
    size_t received = 0;

    while (received < length) {
        ssize_t result = read(fd, cursor + received, length - received);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (result == 0) {
            if (received == 0) {
                return 0;
            }
            errno = EPIPE;
            return -1;
        }
        received += (size_t)result;
    }
    return 1;
}
