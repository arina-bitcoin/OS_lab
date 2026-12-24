#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stddef.h>

#include "config.h"

#define CMD_PING        "PING"
#define CMD_HEARTBEAT   "HEARTBEAT"
#define CMD_HEARTBIT    "HEARTBIT"
#define CMD_START       "START"
#define CMD_STOP        "STOP"
#define CMD_TIME        "TIME"
#define CMD_SHUTDOWN    "SHUTDOWN"

static inline void worker_queue_name(
    int id,
    char *buffer,
    size_t buffer_size
) {
    snprintf(
        buffer,
        buffer_size,
        WORKER_QUEUE_PREFIX "%d",
        id
    );
}

#endif
