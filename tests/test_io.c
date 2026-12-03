#include "io.h"

#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    int fd;
    const char* text;
} Writer;

static void* write_fragmented(void* argument) {
    Writer* writer = argument;
    size_t length = strlen(writer->text);
    for (size_t i = 0; i < length; i++) {
        assert(write_all(writer->fd, writer->text + i, 1) == 0);
    }
    close(writer->fd);
    return NULL;
}

static void test_fragmented_pipe_read(void) {
    int fds[2];
    assert(pipe(fds) == 0);
    Writer writer = {.fd = fds[1], .text = "full pipe message"};
    pthread_t thread;
    assert(pthread_create(&thread, NULL, write_fragmented, &writer) == 0);

    char buffer[sizeof("full pipe message")];
    assert(read_all(fds[0], buffer, sizeof(buffer) - 1) == 1);
    buffer[sizeof(buffer) - 1] = '\0';
    assert(strcmp(buffer, writer.text) == 0);
    assert(pthread_join(thread, NULL) == 0);
    assert(read_all(fds[0], buffer, 1) == 0);
    close(fds[0]);
}

static void test_truncated_read(void) {
    int fds[2];
    assert(pipe(fds) == 0);
    assert(write_all(fds[1], "xy", 2) == 0);
    close(fds[1]);
    char buffer[4];
    assert(read_all(fds[0], buffer, sizeof(buffer)) == -1);
    assert(errno == EPIPE);
    close(fds[0]);
}

int main(void) {
    test_fragmented_pipe_read();
    test_truncated_read();
    puts("io tests: ok");
    return 0;
}
