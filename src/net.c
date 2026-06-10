#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "net.h"

void net_set_reuse_addr(int fd) {
    int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
}

void net_set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int net_create_listener(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); exit(1); }

    net_set_reuse_addr(fd);
    net_set_nonblocking(fd);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port   = htons(port),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }
    if (listen(fd, 128) < 0) {
        perror("listen"); exit(1);
    }
    return fd;
}

int net_accept(int server_fd) {
    struct sockaddr_in client_addr = {};
    socklen_t len = sizeof(client_addr);
    int fd = accept(server_fd, (struct sockaddr *)&client_addr, &len);
    return fd;  // caller checks for -1
}