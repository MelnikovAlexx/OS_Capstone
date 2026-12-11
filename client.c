#define _GNU_SOURCE 

#include "client.h"
#include "io.h"

#include <unistd.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>


int main() {
    long socket_fd = syscall(SYS_socket, AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        const char error[] = "Error: socket failed\n";
        write_all(2, error, sizeof(error) - 1);
        return 1;
    }

    struct sockaddr_in server_address = {0};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr) != 1) {
        const char error[] = "Error: inet_pton failed\n";
        write_all(2, error, sizeof(error) - 1);
        syscall(SYS_close, socket_fd);
        return 1;
    }

    if (syscall(SYS_connect, socket_fd, &server_address, sizeof(server_address)) == -1) {
        const char error[] = "Error: sys connect\n";
        write_all(2, error, sizeof(error) - 1);
        syscall(SYS_close, socket_fd);
        return 1;
    }

    const char connected[] = "Connected to server\n";
    write_all(1, connected, sizeof(connected) - 1);
    
    struct pollfd fds[2];
    fds[0].fd = 0; 
    fds[0].events = POLLIN;
    fds[0].revents = 0;

    fds[1].fd = (int)socket_fd;
    fds[1].events = POLLIN;
    fds[1].revents = 0;

    int stdin_open = 1;
    while (1) {
        long result = syscall(SYS_poll, fds, 2, -1);
        if (result == -1) {
            if (errno == EINTR)
                continue;
            break;
        }
        
        if (stdin_open && (fds[0].revents & POLLIN)) {
            char buffer[BUFFER_SIZE];
            long bytes_read = syscall(SYS_read, 0, buffer, sizeof(buffer));

            if (bytes_read == -1) {
                if (errno == EINTR)
                    continue;
                break;
            }
            if (bytes_read == 0) {
                stdin_open = 0;
                fds[0].fd = -1;
                syscall(SYS_shutdown, socket_fd, SHUT_WR);
            } else {
                if (send_all(socket_fd, buffer, (size_t)bytes_read) == 1)
                    break;
            }
        }

        if (fds[1].revents & POLLIN) {
            char buffer[BUFFER_SIZE];
            long bytes_read = syscall(SYS_read, socket_fd, buffer, sizeof(buffer));

            if (bytes_read == -1) {
                if (errno == EINTR) 
                    continue;
                break;
            }
            if (bytes_read == 0)
                break;
            if (write_all(1, buffer, (size_t)bytes_read) == -1)
                break;
        }

        if (fds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) 
            break;

        if (stdin_open && (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL))) {
            stdin_open = 0;
            fds[0].fd = -1;
            syscall(SYS_shutdown, socket_fd, SHUT_WR);
        }
    }

    syscall(SYS_close, socket_fd);
    const char disconnected[] = "\nDisconnected from server\n";
    write_all(1, disconnected, sizeof(disconnected) - 1);

    return 0;
}
