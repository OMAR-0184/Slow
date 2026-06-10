#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define RBUF_SIZE 4096
#define WBUF_SIZE 4096

typedef enum {
    CONN_STATE_REQ,   // waiting to read a request
    CONN_STATE_RES,   // waiting to write a response
    CONN_STATE_END,   // close this connection
} ConnState;

typedef struct {
    int       fd;
    ConnState state;

    uint8_t   rbuf[RBUF_SIZE];
    size_t    rbuf_size;

    uint8_t   wbuf[WBUF_SIZE];
    size_t    wbuf_size;
    size_t    wbuf_sent;
} Conn;

Conn *conn_new(int fd);
void  conn_free(Conn *conn);
void  conn_do_request(Conn *conn);
void  conn_do_response(Conn *conn);