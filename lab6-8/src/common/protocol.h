
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdio.h>
#include <stddef.h>

#define RABBITMQ_HOST "localhost"
#define RABBITMQ_PORT 5672
#define RABBITMQ_USER "guest"
#define RABBITMQ_PASSWORD "guest"
#define RABBITMQ_VHOST "/"

#define WORKER_QUEUE_PREFIX "worker."
#define MANAGER_REPLY_QUEUE "manager.replies"

#define MESSAGE_MAX_SIZE 256

#define CMD_PING        "PING"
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
