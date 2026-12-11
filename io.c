#define _GNU_SOURCE

#include "io.h"

#include <unistd.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <errno.h>
#include <string.h>

int write_all(long fd, const char *buffer, size_t size) {
    while (size > 0) {
        long result = syscall(SYS_write, fd, buffer, size);
        if (result == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (result == 0)
            return -1;

        buffer += result;
        size -= (size_t)result;
    }
    return 0;
}

int send_all(long fd, const char *buffer, size_t size) {
    size_t total = 0;

    while (total < size) {
        long result = syscall(SYS_sendto, fd, buffer + total, size - total, MSG_NOSIGNAL, NULL, 0);
        if (result == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (result == 0)
            return -1;

        total += (size_t)result;
    }
    return 0;
}

int send_response(int fd, const char *message) {
    return send_all(fd, message, strlen(message));
}

void print_message(const char *message) {
    write_all(1, message, strlen(message));
}

