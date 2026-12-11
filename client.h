#ifndef CLIENT_H
#define CLIENT_H

#include <stddef.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 16
#define MAX_USERNAME 32

#define HISTORY_FILE "history.dat"

typedef struct {
    int fd;
    int authenticated;
    char username[MAX_USERNAME];
    char input[BUFFER_SIZE];
    size_t input_len;
} Client;

#endif
