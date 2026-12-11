#define _GNU_SOURCE

#include "users.h"
#include "io.h"

#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>


int valid_username(const char *username) {
    size_t length = strlen(username);
    if (length == 0 || length >= MAX_USERNAME)
        return 0;

    for (size_t i = 0; i < length; i++) {
        char c = username[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return 1;
}


int username_taken(Client clients[], const char *username) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd != -1 &&
            clients[i].authenticated &&
            strcmp(clients[i].username, username) == 0)
            return 1;
    }
    return 0;
}


Client *find_user(Client clients[], const char *username) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd != -1 &&
            clients[i].authenticated &&
            strcmp(clients[i].username, username) == 0)
            return &clients[i];
    }
    return NULL;
}


void disconnect_client(Client *client) {
    if (client->fd != -1)
        syscall(SYS_close, client->fd);

    client->fd = -1;
    client->authenticated = 0;
    client->username[0] = '\0';
    client->input_len = 0;

    print_message("Client disconnected\n");
}

