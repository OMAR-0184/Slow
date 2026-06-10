#include "server.h"

int main() {
    int fd = server_init(6379);
    server_run(fd);
    return 0;
}