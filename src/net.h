#pragma once

int  net_create_listener(int port);
int  net_accept(int server_fd);
void net_set_nonblocking(int fd);
void net_set_reuse_addr(int fd);