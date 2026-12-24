#ifndef HEARTBEAT_SENDER_H
#define HEARTBEAT_SENDER_H

#include <rabbitmq-c/amqp.h>

int heartbeat_sender_send(
    amqp_connection_state_t conn,
    int worker_id
);

#endif
