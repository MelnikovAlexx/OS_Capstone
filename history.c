#define _GNU_SOURCE

#include "history.h"
#include "client.h"
#include "io.h"

#include <unistd.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>


typedef struct {
    uint16_t sender_len;
    uint16_t recipient_len;
    uint16_t message_len;
} MessageHeader;


int save_message(const char *sender, const char *recipient, const char *message) {
    MessageHeader header;

    header.sender_len = (uint16_t)strlen(sender);
    header.recipient_len = (uint16_t)strlen(recipient);
    header.message_len = (uint16_t)strlen(message);

    long fd = syscall(SYS_openat, AT_FDCWD, HISTORY_FILE,
                      O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd == -1)
        return -1;

    int result = 0;
    if (write_all(fd, (const char *)&header, sizeof(header)) == -1)
        result = -1;
    if (result == 0 && write_all(fd, sender, header.sender_len) == -1)
        result = -1;
    if (result == 0 && write_all(fd, recipient, header.recipient_len) == -1)
        result = -1;
    if (result == 0 && write_all(fd, message, header.message_len) == -1)
        result = -1;

    syscall(SYS_close, fd);
    return result;
}


static int read_exact(long fd, char *buffer, size_t size) {
    size_t total = 0;

    while (total < size) {
        long result = syscall(SYS_read, fd,  buffer + total, size - total);
        if (result == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (result == 0) {
            if (total == 0)
                return 0;
            return -1;
        }

        total += (size_t)result;
    }
    return 1;
}


void show_history(int client_fd, const char *username, const char *peer, const char *query) {
    long fd = syscall(SYS_openat, AT_FDCWD, HISTORY_FILE,  O_RDONLY, 0);
    if (fd == -1) {
        send_response(client_fd, "END\n");
        return;
    }

    while (1) {
        MessageHeader header;
        int result = read_exact(fd, (char *)&header, sizeof(header));
        if (result == 0 || result == -1)
            break;

        if (header.sender_len == 0 ||
            header.sender_len >= MAX_USERNAME ||
            header.recipient_len == 0 ||
            header.recipient_len >= MAX_USERNAME ||
            header.message_len >= BUFFER_SIZE)
            break;

        char sender[MAX_USERNAME];
        char recipient[MAX_USERNAME];
        char message[BUFFER_SIZE];

        if (read_exact(fd, sender, header.sender_len) != 1)
            break;
        if (read_exact(fd, recipient, header.recipient_len) != 1)
            break;
        if (read_exact(fd, message, header.message_len) != 1)
            break;

        sender[header.sender_len] = '\0';
        recipient[header.recipient_len] = '\0';
        message[header.message_len] = '\0';

        int same_conversation = (strcmp(sender, username) == 0 && strcmp(recipient, peer) == 0) 
            || (strcmp(sender, peer) == 0 && strcmp(recipient, username) == 0);
        if (!same_conversation)
            continue;
        if (query != NULL && strstr(message, query) == NULL)
            continue;

        send_response(client_fd, "MESSAGE ");
        send_response(client_fd, sender);
        send_response(client_fd, " ");
        send_response(client_fd, message);
        send_response(client_fd, "\n");
    }
    send_response(client_fd, "END\n");
    syscall(SYS_close, fd);
}

