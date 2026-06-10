#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "conn.h"

Conn *conn_new(int fd) {
    Conn *c = calloc(1, sizeof(Conn));
    c->fd    = fd;
    c->state = CONN_STATE_REQ;
    return c;
}

void conn_free(Conn *c) {
    close(c->fd);
    free(c);
}

// ---------- request side ----------

static bool try_fill_buffer(Conn *c) {
    size_t cap = RBUF_SIZE - c->rbuf_size;
    ssize_t n  = read(c->fd, c->rbuf + c->rbuf_size, cap);

    if (n < 0 && errno == EAGAIN) return false;  // no data yet, try later
    if (n <= 0) { c->state = CONN_STATE_END; return false; }

    c->rbuf_size += n;
    return true;
}

static void try_process_request(Conn *c) {
    // placeholder: just echo back whatever arrived
    // replace this with your RESP parser later
    memcpy(c->wbuf, c->rbuf, c->rbuf_size);
    c->wbuf_size = c->rbuf_size;
    c->rbuf_size = 0;
    c->state     = CONN_STATE_RES;
}

void conn_do_request(Conn *c) {
    while (try_fill_buffer(c)) {}
    if (c->rbuf_size > 0)
        try_process_request(c);
}

// ---------- response side ----------

static bool try_flush_buffer(Conn *c) {
    ssize_t n = write(c->fd,
                      c->wbuf + c->wbuf_sent,
                      c->wbuf_size - c->wbuf_sent);

    if (n < 0 && errno == EAGAIN) return false;
    if (n <= 0) { c->state = CONN_STATE_END; return false; }

    c->wbuf_sent += n;
    if (c->wbuf_sent == c->wbuf_size) {
        c->wbuf_size = 0;  // fully flushed
        c->wbuf_sent = 0;
        c->state     = CONN_STATE_REQ;
        return false;
    }
    return true;
}

void conn_do_response(Conn *c) {
    while (try_flush_buffer(c)) {}
}