#include "heartbeat_sender.h"

#include "config.h"
#include "message.h"
#include "rabbitmq_client.h"

int heartbeat_sender_send(
    amqp_connection_state_t conn,
    int worker_id
) {
    if (conn == NULL) {
        return -1;
    }

    char message[MESSAGE_MAX_SIZE];

    if (message_format_heartbeat(
            message,
            sizeof(message),
            worker_id
        ) != 0) {
        return -1;
    }

    return rabbitmq_publish_on_connection(
        conn,
        MANAGER_REPLY_QUEUE,
        message
    );
}
