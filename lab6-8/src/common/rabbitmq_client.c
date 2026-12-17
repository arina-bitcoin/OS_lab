#include "rabbitmq_client.h"
#include "protocol.h"

#include <stdio.h>
#include <string.h>
#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>

int rabbitmq_send_to_worker(int id, const char *message) {
    if (message == NULL) {
        fprintf(stderr, "RabbitMQ: message is NULL\n");
        return -1;
    }

    amqp_connection_state_t connection = amqp_new_connection();

    if (connection == NULL) {
        fprintf(stderr, "RabbitMQ: cannot create connection\n");
        return -1;
    }

    amqp_socket_t *socket = amqp_tcp_socket_new(connection);

    if (socket == NULL) {
        fprintf(stderr, "RabbitMQ: cannot create socket\n");
        amqp_destroy_connection(connection);
        return -1;
    }

    int status = amqp_socket_open(
        socket,
        RABBITMQ_HOST,
        RABBITMQ_PORT
    );

    if (status != AMQP_STATUS_OK) {
        fprintf(stderr, "RabbitMQ: socket error: %s\n",
                amqp_error_string2(status));
        amqp_destroy_connection(connection);
        return -1;
    }

    amqp_rpc_reply_t reply = amqp_login(
        connection,
        RABBITMQ_VHOST,
        0,
        131072,
        0,
        AMQP_SASL_METHOD_PLAIN,
        RABBITMQ_USER,
        RABBITMQ_PASSWORD
    );

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        fprintf(stderr, "RabbitMQ: login failed\n");
        amqp_destroy_connection(connection);
        return -1;
    }

    amqp_channel_open(connection, 1);
    reply = amqp_get_rpc_reply(connection);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        fprintf(stderr, "RabbitMQ: cannot open channel\n");
        amqp_connection_close(connection, AMQP_REPLY_SUCCESS);
        amqp_destroy_connection(connection);
        return -1;
    }

    char queue_name[64];
    worker_queue_name(id, queue_name, sizeof(queue_name));

    amqp_queue_declare(
        connection,
        1,
        amqp_cstring_bytes(queue_name),
        0,
        1,
        0,
        0,
        amqp_empty_table
    );

    reply = amqp_get_rpc_reply(connection);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        fprintf(stderr, "RabbitMQ queue declaration failed\n");
        fprintf(stderr, "Reply type: %d\n", reply.reply_type);
        fprintf(stderr, "Reply method ID: %u\n", reply.reply.id);

        if (reply.reply.decoded != NULL) {
            amqp_channel_close_t *error =
                (amqp_channel_close_t *)reply.reply.decoded;

            fprintf(stderr, "Error code: %u\n", error->reply_code);
            fprintf(stderr, "Error message: %.*s\n",
                    (int)error->reply_text.len,
                    (char *)error->reply_text.bytes);
        } else {
            fprintf(stderr, "No decoded error details\n");
        }

        amqp_destroy_connection(connection);
        return -1;
    }



    status = amqp_basic_publish(
        connection,
        1,
        amqp_empty_bytes,
        amqp_cstring_bytes(queue_name),
        0,
        0,
        NULL,
        amqp_cstring_bytes(message)
    );

    if (status != AMQP_STATUS_OK) {
        fprintf(stderr, "RabbitMQ: publish failed: %s\n",
                amqp_error_string2(status));
        amqp_channel_close(connection, 1, AMQP_REPLY_SUCCESS);
        amqp_connection_close(connection, AMQP_REPLY_SUCCESS);
        amqp_destroy_connection(connection);
        return -1;
    }

    printf("RabbitMQ: message sent to %s: %s\n",
           queue_name, message);

    amqp_channel_close(connection, 1, AMQP_REPLY_SUCCESS);
    amqp_connection_close(connection, AMQP_REPLY_SUCCESS);
    amqp_destroy_connection(connection);

    return 0;
}
