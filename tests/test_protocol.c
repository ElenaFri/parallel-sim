#include "protocol.h"

#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
    int fd;
    const char *text;
} FragmentedWriter;

static void *write_fragmented_frame(void *argument) {
    FragmentedWriter *writer = argument;
    uint32_t length = htonl((uint32_t)strlen(writer->text));
    const unsigned char *parts[] = {(const unsigned char *)&length, (const unsigned char *)writer->text};
    const size_t sizes[] = {sizeof(length), strlen(writer->text)};

    for (size_t part = 0; part < 2; part++) {
        for (size_t i = 0; i < sizes[part]; i++) {
            assert(write_full(writer->fd, parts[part] + i, 1) == 0);
        }
    }
    close(writer->fd);
    return NULL;
}

static void test_framed_pipe_stream(void) {
    int sockets[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);

    assert(write_frame(sockets[0], "one", 3) == 0);
    assert(write_frame(sockets[0], "second", 6) == 0);
    char buffer[16];
    size_t length;
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == 1);
    assert(length == 3 && memcmp(buffer, "one", 3) == 0);
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == 1);
    assert(length == 6 && memcmp(buffer, "second", 6) == 0);

    close(sockets[0]);
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == 0);
    close(sockets[1]);
}

static void test_fragmented_frame_and_truncated_frame(void) {
    int sockets[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    FragmentedWriter writer = {.fd = sockets[0], .text = "fragmented"};
    pthread_t thread;
    assert(pthread_create(&thread, NULL, write_fragmented_frame, &writer) == 0);

    char buffer[32];
    size_t length;
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == 1);
    assert(length == strlen(writer.text));
    assert(memcmp(buffer, writer.text, length) == 0);
    assert(pthread_join(thread, NULL) == 0);
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == 0);
    close(sockets[1]);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    uint32_t partial_length = htonl(4);
    assert(write_full(sockets[0], &partial_length, sizeof(partial_length)) == 0);
    assert(write_full(sockets[0], "xy", 2) == 0);
    close(sockets[0]);
    assert(read_frame(sockets[1], buffer, sizeof(buffer), &length) == -1);
    assert(errno == ECONNRESET);
    close(sockets[1]);
}

static void test_client_message_framing(void) {
    int sockets[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    assert(send_client_message(sockets[0], 1, "prompt") == 0);
    assert(send_client_message(sockets[0], 2, "notice") == 0);
    assert(send_client_message(sockets[0], 0, "") == 0);

    uint8_t type;
    char payload[32];
    size_t length;
    assert(receive_client_message(sockets[1], &type, payload, sizeof(payload), &length) == 1);
    assert(type == 1 && length == 6 && strcmp(payload, "prompt") == 0);
    assert(receive_client_message(sockets[1], &type, payload, sizeof(payload), &length) == 1);
    assert(type == 2 && length == 6 && strcmp(payload, "notice") == 0);
    assert(receive_client_message(sockets[1], &type, payload, sizeof(payload), &length) == 1);
    assert(type == 0 && length == 0 && payload[0] == '\0');

    close(sockets[0]);
    assert(receive_client_message(sockets[1], &type, payload, sizeof(payload), &length) == 0);
    close(sockets[1]);
}

int main(void) {
    test_framed_pipe_stream();
    test_fragmented_frame_and_truncated_frame();
    test_client_message_framing();
    puts("protocol tests: ok");
    return 0;
}
