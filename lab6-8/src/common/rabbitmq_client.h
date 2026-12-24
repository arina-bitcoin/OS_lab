#ifndef RABBITMQ_CLIENT_H
#define RABBITMQ_CLIENT_H

#include <signal.h>

typedef void (*worker_command_handler)(
    int id,
    const char *message,
    volatile sig_atomic_t *running
);

typedef int (*rabbitmq_heartbeat_sender)(
    int worker_id,
    void *context
);

int rabbitmq_send_to_worker(int id, const char *message);

int rabbitmq_receive_from_worker(
    int id,
    volatile sig_atomic_t *running,
    worker_command_handler handler,
    rabbitmq_heartbeat_sender heartbeat_sender
);

int rabbitmq_publish_on_connection(
    void *connection,
    const char *queue_name,
    const char *message
);

int rabbitmq_send_heartbeat(int id);

int rabbitmq_open_heartbeat_consumer(void);

int rabbitmq_get_heartbeat_fd(void);

int rabbitmq_receive_heartbeat_nonblock(int *worker_id);

void rabbitmq_close_heartbeat_consumer(void);

#endif
