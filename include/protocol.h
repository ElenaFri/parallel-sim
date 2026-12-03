#pragma once

#include <stddef.h>
#include <stdint.h>

int write_full(int fd, const void *buffer, size_t length);
int read_full(int fd, void *buffer, size_t length);
int write_frame(int fd, const void *buffer, size_t length);
int read_frame(int fd, void *buffer, size_t capacity, size_t *length);
int send_client_message(int fd, uint8_t type, const char *payload);
int receive_client_message(int fd, uint8_t *type, char *payload, size_t capacity, size_t *length);
