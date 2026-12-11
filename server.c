#define _GNU_SOURCE

#include "client.h"
#include "io.h"
#include "history.h"
#include "users.h"
#include "protocol.h"

#include <unistd.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <errno.h>
#include <string.h>
#include <stddef.h>
#include <fcntl.h>
#include <stdint.h>


int main() {
    long server_fd = syscall(SYS_socket, AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        print_message("Error: socket failed\n");
        return 1;
    }

    int reuse = 1;
    syscall(SYS_setsockopt, server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (syscall(SYS_bind, server_fd, &address, sizeof(address)) == -1) {
        print_message("Error: bind failed\n");
        syscall(SYS_close, server_fd);
        return 1;
    }
    if (syscall(SYS_listen, server_fd, 5) == -1) {
        print_message("Error: listen failed\n");
        syscall(SYS_close, server_fd);
        return 1;
    }


    Client clients[MAX_CLIENTS] = {0};
    struct pollfd fds[MAX_CLIENTS + 1];
    fds[0].fd = (int)server_fd;
    fds[0].events = POLLIN;
    fds[0].revents = 0;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;

        fds[i + 1].fd = -1;
        fds[i + 1].events = POLLIN;
        fds[i + 1].revents = 0;
    }

    print_message("Server is waiting for connections...\n");

    while (1) {
        long poll_result = syscall(SYS_poll, fds, MAX_CLIENTS + 1, -1);
        if (poll_result == -1) {
            if (errno == EINTR)
                continue;
            print_message("Error: poll failed\n");
            break;
        }

        if (fds[0].revents & POLLIN) {
            long client_fd = syscall(SYS_accept, server_fd, NULL, NULL);
            if (client_fd == -1) {
                if (errno == EINTR)
                    continue;
                print_message("Error: accept failed\n");
            } else {
                int slot = -1;
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i].fd == -1) {
                        slot = i;
                        break;
                    }
                }
                
                if (slot == -1) {
                    send_response((int)client_fd, "ERROR Server full\n");
                    syscall(SYS_close, client_fd);
                } else {
                    clients[slot].fd = (int)client_fd;
                    clients[slot].authenticated = 0;
                    clients[slot].username[0] = '\0';
                    clients[slot].input_len = 0;
                    
                    fds[slot + 1].fd = (int)client_fd;
                    fds[slot + 1].events = POLLIN;
                    fds[slot + 1].revents = 0;

                    print_message("New client connected\n");
                }
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            Client *client = &clients[i];
            struct pollfd *pfd = &fds[i + 1];
            
            if (client->fd == -1)
                continue;

            int disconnected = 0;
            if (pfd->revents & POLLIN) {
                char buffer[BUFFER_SIZE];
                long bytes_read = syscall(SYS_read, client->fd, buffer, sizeof(buffer));
                if (bytes_read == -1) {
                    if (errno == EINTR)
                        continue;
                    disconnected = 1;
                } else if (bytes_read == 0) {
                    disconnected = 1;
                } else {
                    for (long j = 0; j < bytes_read; j++) {
                        if (buffer[j] == '\n') {
                            client->input[client->input_len] = '\0';
                            process_line(client, clients, client->input);
                            client->input_len = 0;
                        } else {
                            if (client->input_len >= BUFFER_SIZE - 1) {
                                send_response(client->fd, "ERROR Command is too long\n");
                                disconnected = 1;
                                break;
                            }
                            client->input[client->input_len++] = buffer[j];
                        }
                    }
                }
            }
            
            if (pfd->revents & (POLLERR | POLLNVAL))
                disconnected = 1;
            if ((pfd->revents & POLLHUP) && !(pfd->revents & POLLIN))
                disconnected = 1;
            
            if (disconnected) {
                disconnect_client(client);
                pfd->fd = -1;
                pfd->revents = 0;
            }
        }
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd != -1) 
            syscall(SYS_close, clients[i].fd);
    }

    syscall(SYS_close, server_fd);
    return 0;
}










