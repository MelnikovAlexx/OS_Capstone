#ifndef IO_H
#define IO_H

#include <stddef.h>

int write_all(long fd, const char *buffer, size_t size);
int send_all(long fd, const char *buffer, size_t size);
int send_response(int fd, const char *message);
void print_message(const char *message);

#endif
