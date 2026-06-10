#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/epoll.h>
#include "net.h"
#include "conn.h"
#include "server.h"

#define MAX_EVENTS  64
#define MAX_CONNS  1024

static Conn *conns[MAX_CONNS];  // fd → Conn*
static int   epoll_fd;

static void epoll_add(int fd, uint32_t events) {
    struct epoll_event ev = { .events = events, .data.fd = fd };
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &ev);
}

static void epoll_mod(int fd, uint32_t events) {
    struct epoll_event ev = { .events = events, .data.fd = fd };
    epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &ev);
}

int server_init(int port) {
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) { perror("epoll_create1"); exit(1); }

    int server_fd = net_create_listener(port);
    epoll_add(server_fd, EPOLLIN);

    printf("Listening on port %d\n", port);
    return server_fd;
}

static void accept_new_conn(int server_fd) {
    int fd = net_accept(server_fd);
    if (fd < 0) return;

    net_set_nonblocking(fd);

    if (fd >= MAX_CONNS) { close(fd); return; }  // too many conns

    conns[fd] = conn_new(fd);
    epoll_add(fd, EPOLLIN | EPOLLET);
}

static void handle_conn(Conn *c) {
    if (c->state == CONN_STATE_REQ)
        conn_do_request(c);

    if (c->state == CONN_STATE_RES)
        conn_do_response(c);

    // update epoll interest based on new state
    if (c->state == CONN_STATE_REQ)
        epoll_mod(c->fd, EPOLLIN  | EPOLLET);
    else if (c->state == CONN_STATE_RES)
        epoll_mod(c->fd, EPOLLOUT | EPOLLET);
}

void server_run(int server_fd) {
    struct epoll_event events[MAX_EVENTS];

    while (1) {
        int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);

        for (int i = 0; i < n; i++) {
            int fd = events[i].data.fd;

            if (fd == server_fd) {
                accept_new_conn(server_fd);         // new client
            } else {
                Conn *c = conns[fd];
                handle_conn(c);

                if (c->state == CONN_STATE_END) {   // clean up dead conn
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                    conns[fd] = NULL;
                    conn_free(c);
                }
            }
        }
    }
}