#define _GNU_SOURCE

#include "protocol.h"
#include "io.h"
#include "history.h"
#include "users.h"

#include <string.h>

void process_line(Client *client, Client clients[], char *line) {
    size_t length = strlen(line);
    if (length > 0 && line[length - 1] == '\r')
        line[length - 1] = '\0';

    if (!client->authenticated) {
        if (strncmp(line, "LOGIN ", 6) != 0) {
            send_response(client->fd, "ERROR Login required\n");
            return;
        }

        const char *username = line + 6;
        if (!valid_username(username)) {
            send_response(client->fd, "ERROR Invalid login\n");
            return;
        }
        if (username_taken(clients, username)) {
            send_response(client->fd, "ERROR Login has already been taken\n");
            return;
        }

        strcpy(client->username, username);
        client->authenticated = 1;
        send_response(client->fd, "OK\n");
        print_message("User logged in\n");
        return;
    }


    if (strncmp(line, "HISTORY ", 8) == 0) {
        char *peer = line + 8;

        if (!valid_username(peer) || strchr(peer, ' ') != NULL) {
            send_response(client->fd, "ERROR Invalid HISTORY command\n");
            return;
        }
        show_history(client->fd, client->username, peer, NULL);
        return;
    }


    if (strncmp(line, "SEARCH ", 7) == 0) {
        char *peer = line + 7;
        char *separator = strchr(peer, ' ');

        if (separator == NULL || separator[1] == '\0') {
            send_response(client->fd,  "ERROR Invalid SEARCH command\n");
            return;
        }
        *separator = '\0';

        if (!valid_username(peer)) {
            send_response(client->fd, "ERROR Invalid recipient\n");
            return;
        }

        char *query = separator + 1;
        show_history(client->fd, client->username, peer, query);
        return;
    }


    if (strncmp(line, "SEND ", 5) == 0) {
        char *recipient_name = line + 5;
        char *separator = strchr(recipient_name, ' ');

        if (separator == NULL || separator[1] == '\0') {
            send_response(client->fd, "ERROR Invalid SEND command\n");
            return;
        }
        *separator = '\0';

        if (!valid_username(recipient_name)) {
            send_response(client->fd, "ERROR Invalid recipient\n");
            return;
        }

        char *message = separator + 1;
        Client *recipient = find_user(clients, recipient_name);
        if (recipient == NULL) {
            send_response(client->fd, "ERROR User is not found\n");
            return;
        }

        if (save_message(client->username, recipient_name, message) == -1) {
            send_response(client->fd, "ERROR Cannot save message\n");
            return;
        }

        char response[BUFFER_SIZE + MAX_USERNAME + 16];

        size_t pos = 0;
        size_t username_len = strlen(client->username);
        size_t message_len = strlen(message);

        memcpy(response + pos, "MESSAGE ", 8);
        pos += 8;

        memcpy(response + pos, client->username, username_len);
        pos += username_len;
        response[pos++] = ' ';

        memcpy(response + pos, message, message_len);
        pos += message_len;
        response[pos++] = '\n';

        if (send_all(recipient->fd, response, pos) == -1) {
            send_response(client->fd, "ERROR Delivery is failed\n");
            return;
        }

        send_response(client->fd, "OK\n");
        return;
    }

    send_response(client->fd, "ERROR Unknown command\n");
}

