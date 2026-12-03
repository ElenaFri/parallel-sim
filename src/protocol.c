#include "protocol.h"

#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CLIENT_FRAME_MAX 4096

int write_full(int fd, const void *buffer, size_t length) {
    const unsigned char *cursor = buffer;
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

int read_full(int fd, void *buffer, size_t length) {
    unsigned char *cursor = buffer;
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
            errno = ECONNRESET;
            return -1;
        }
        received += (size_t)result;
    }

    return 1;
}

int write_frame(int fd, const void *buffer, size_t length) {
    if (length > UINT32_MAX) {
        errno = EMSGSIZE;
        return -1;
    }

    uint32_t network_length = htonl((uint32_t)length);
    if (write_full(fd, &network_length, sizeof(network_length)) < 0) {
        return -1;
    }
    return write_full(fd, buffer, length);
}

int read_frame(int fd, void *buffer, size_t capacity, size_t *length) {
    uint32_t network_length;
    int result = read_full(fd, &network_length, sizeof(network_length));
    if (result <= 0) {
        return result;
    }

    size_t frame_length = ntohl(network_length);
    if (frame_length > capacity) {
        errno = EMSGSIZE;
        return -1;
    }
    if (read_full(fd, buffer, frame_length) != 1) {
        return -1;
    }

    if (length != NULL) {
        *length = frame_length;
    }
    return 1;
}

static int send_full_socket(int fd, const void *buffer, size_t length) {
    const unsigned char *cursor = buffer;
    size_t sent = 0;

    while (sent < length) {
        ssize_t result = send(fd, cursor + sent, length - sent, MSG_NOSIGNAL);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (result == 0) {
            errno = EPIPE;
            return -1;
        }
        sent += (size_t)result;
    }

    return 0;
}

int send_client_message(int fd, uint8_t type, const char *payload) {
    if (payload == NULL) {
        errno = EINVAL;
        return -1;
    }

    size_t payload_length = strlen(payload);
    if (payload_length >= CLIENT_FRAME_MAX) {
        errno = EMSGSIZE;
        return -1;
    }

    uint32_t frame_length = htonl((uint32_t)(payload_length + 1));
    if (send_full_socket(fd, &frame_length, sizeof(frame_length)) < 0 ||
        send_full_socket(fd, &type, sizeof(type)) < 0) {
        return -1;
    }
    return send_full_socket(fd, payload, payload_length);
}

int receive_client_message(int fd, uint8_t *type, char *payload, size_t capacity, size_t *length) {
    unsigned char frame[CLIENT_FRAME_MAX];
    size_t frame_length;
    int result = read_frame(fd, frame, sizeof(frame), &frame_length);
    if (result <= 0) {
        return result;
    }
    if (frame_length == 0 || frame_length - 1 >= capacity) {
        errno = EMSGSIZE;
        return -1;
    }

    if (type != NULL) {
        *type = frame[0];
    }
    size_t payload_length = frame_length - 1;
    memcpy(payload, frame + 1, payload_length);
    payload[payload_length] = '\0';
    if (length != NULL) {
        *length = payload_length;
    }
    return 1;
}
