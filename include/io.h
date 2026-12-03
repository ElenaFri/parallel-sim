#pragma once

#include <stddef.h>

int write_all(int fd, const void* buffer, size_t length);
int read_all(int fd, void* buffer, size_t length);
