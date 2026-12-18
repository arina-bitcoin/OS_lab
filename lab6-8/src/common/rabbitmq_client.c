
#include "rabbitmq_client.h"
#include "protocol.h"
#include "message.h"

#include <sys/time.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>

#define RABBITMQ_CHANNEL 1

#define DEFAULT_HEARTBEAT_INTERVAL_MS 1000

static int heartbeat_interval_ms =
    DEFAULT_HEARTBEAT_INTERVAL_MS;

static amqp_connection_state_t heartbeat_consumer_conn = NULL;

static long long get_time_ms(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000LL
         + ts.tv_nsec / 1000000LL;
}

static void log_rpc_error(
    const char *context,
    amqp_rpc_reply_t reply
) {
    fprintf(
        stderr,
        "RabbitMQ: %s failed (type: %d)\n",
        context,
        reply.reply_type
    );

    if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION) {
        fprintf(
            stderr,
            "Library error: %s\n",
            amqp_error_string2(reply.library_error)
        );
    }
    else if (reply.reply_type == AMQP_RESPONSE_SERVER_EXCEPTION) {
        fprintf(
            stderr,
            "Server method ID: %u\n",
            reply.reply.id
        );

        if (reply.reply.id == AMQP_CHANNEL_CLOSE_METHOD &&
            reply.reply.decoded != NULL) {

            amqp_channel_close_t *err =
                (amqp_channel_close_t *)reply.reply.decoded;

            fprintf(
                stderr,
                "Channel error %u: %.*s\n",
                err->reply_code,
                (int)err->reply_text.len,
                (char *)err->reply_text.bytes
            );
        }
        else if (reply.reply.id == AMQP_CONNECTION_CLOSE_METHOD &&
                 reply.reply.decoded != NULL) {

            amqp_connection_close_t *err =
                (amqp_connection_close_t *)reply.reply.decoded;

            fprintf(
                stderr,
                "Connection error %u: %.*s\n",
                err->reply_code,
                (int)err->reply_text.len,
                (char *)err->reply_text.bytes
            );
        }
    }
}

static void rabbitmq_disconnect(
    amqp_connection_state_t conn,
    bool channel_opened,
    bool logged_in
) {
    if (conn == NULL) {
        return;
    }

    if (channel_opened) {
        amqp_channel_close(
            conn,
            RABBITMQ_CHANNEL,
            AMQP_REPLY_SUCCESS
        );
    }

    if (logged_in) {
        amqp_connection_close(conn, AMQP_REPLY_SUCCESS);
    }

    amqp_destroy_connection(conn);
}

static amqp_connection_state_t
rabbitmq_connect_and_open_channel(void) {
    amqp_connection_state_t conn = amqp_new_connection();

    if (conn == NULL) {
        fprintf(stderr, "RabbitMQ: cannot create connection\n");
        return NULL;
    }

    amqp_socket_t *socket = amqp_tcp_socket_new(conn);

    if (socket == NULL) {
        fprintf(stderr, "RabbitMQ: cannot create socket\n");
        rabbitmq_disconnect(conn, false, false);
        return NULL;
    }

    int status = amqp_socket_open(
        socket,
        RABBITMQ_HOST,
        RABBITMQ_PORT
    );

    if (status != AMQP_STATUS_OK) {
        fprintf(
            stderr,
            "RabbitMQ: socket error: %s\n",
            amqp_error_string2(status)
        );

        rabbitmq_disconnect(conn, false, false);
        return NULL;
    }

    amqp_rpc_reply_t reply = amqp_login(
        conn,
        RABBITMQ_VHOST,
        0,
        131072,
        0,
        AMQP_SASL_METHOD_PLAIN,
        RABBITMQ_USER,
        RABBITMQ_PASSWORD
    );

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("login", reply);
        rabbitmq_disconnect(conn, false, false);
        return NULL;
    }

    amqp_channel_open(conn, RABBITMQ_CHANNEL);

    reply = amqp_get_rpc_reply(conn);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("open channel", reply);
        rabbitmq_disconnect(conn, false, true);
        return NULL;
    }

    return conn;
}

static int rabbitmq_declare_durable_queue(
    amqp_connection_state_t conn,
    const char *queue_name
) {
    amqp_queue_declare(
        conn,
        RABBITMQ_CHANNEL,
        amqp_cstring_bytes(queue_name),
        0,
        1,
        0,
        0,
        amqp_empty_table
    );

    amqp_rpc_reply_t reply = amqp_get_rpc_reply(conn);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("queue declaration", reply);
        return -1;
    }

    return 0;
}

static int rabbitmq_publish_message(
    amqp_connection_state_t conn,
    const char *queue_name,
    const char *message
) {
    int status = amqp_basic_publish(
        conn,
        RABBITMQ_CHANNEL,
        amqp_empty_bytes,
        amqp_cstring_bytes(queue_name),
        0,
        0,
        NULL,
        amqp_cstring_bytes(message)
    );

    if (status != AMQP_STATUS_OK) {
        fprintf(
            stderr,
            "RabbitMQ: publish failed: %s\n",
            amqp_error_string2(status)
        );

        return -1;
    }

    return 0;
}

int rabbitmq_publish_on_connection(
    void *connection,
    const char *queue_name,
    const char *message
) {
    return rabbitmq_publish_message(
        (amqp_connection_state_t)connection,
        queue_name,
        message
    );
}

int rabbitmq_send_to_worker(int id, const char *message) {
    if (message == NULL) {
        fprintf(stderr, "RabbitMQ: message is NULL\n");
        return -1;
    }

    amqp_connection_state_t conn =
        rabbitmq_connect_and_open_channel();

    if (conn == NULL) {
        return -1;
    }

    char queue_name[64];

    worker_queue_name(id, queue_name, sizeof(queue_name));

    int result = -1;

    if (rabbitmq_declare_durable_queue(conn, queue_name) == 0 &&
        rabbitmq_publish_message(conn, queue_name, message) == 0) {

        printf(
            "RabbitMQ: message sent to %s: %s\n",
            queue_name,
            message
        );

        result = 0;
    }

    rabbitmq_disconnect(conn, true, true);

    return result;
}

static int rabbitmq_send_heartbeat_on_connection(
    amqp_connection_state_t conn,
    int id
) {
    if (conn == NULL) {
        return -1;
    }

    char message[MESSAGE_MAX_SIZE];

    if (message_format_heartbeat(
            message,
            sizeof(message),
            id
        ) != 0) {
        return -1;
    }

    if (rabbitmq_publish_message(
            conn,
            MANAGER_REPLY_QUEUE,
            message
        ) != 0) {
        return -1;
    }

    return 0;
}

int rabbitmq_send_heartbeat(int id) {
    char message[MESSAGE_MAX_SIZE];

    if (message_format_heartbeat(
            message,
            sizeof(message),
            id
        ) != 0) {
        return -1;
    }

    amqp_connection_state_t conn =
        rabbitmq_connect_and_open_channel();

    if (conn == NULL) {
        return -1;
    }

    int result = -1;

    if (rabbitmq_declare_durable_queue(
            conn,
            MANAGER_REPLY_QUEUE
        ) == 0 &&
        rabbitmq_publish_message(
            conn,
            MANAGER_REPLY_QUEUE,
            message
        ) == 0) {

        result = 0;
    }

    rabbitmq_disconnect(conn, true, true);

    return result;
}

int rabbitmq_receive_from_worker(
    int id,
    volatile sig_atomic_t *running,
    worker_command_handler handler,
    rabbitmq_heartbeat_sender heartbeat_sender
) {
    if (running == NULL || handler == NULL) {
        return -1;
    }

    amqp_connection_state_t conn =
        rabbitmq_connect_and_open_channel();

    if (conn == NULL) {
        return -1;
    }

    char queue_name[64];

    worker_queue_name(
        id,
        queue_name,
        sizeof(queue_name)
    );

    if (rabbitmq_declare_durable_queue(conn, queue_name) != 0) {
        rabbitmq_disconnect(conn, true, true);
        return -1;
    }

    printf(
        "Worker %d: listening on queue %s\n",
        id,
        queue_name
    );

    fflush(stdout);

    amqp_basic_consume(
        conn,
        RABBITMQ_CHANNEL,
        amqp_cstring_bytes(queue_name),
        amqp_empty_bytes,
        0,
        0,
        0,
        amqp_empty_table
    );

    amqp_rpc_reply_t reply = amqp_get_rpc_reply(conn);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("basic consume", reply);
        rabbitmq_disconnect(conn, true, true);
        return -1;
    }

    long long next_heartbeat =
        get_time_ms() + heartbeat_interval_ms;

    while (*running) {
        amqp_envelope_t envelope;

        amqp_maybe_release_buffers(conn);

        long long now = get_time_ms();
        long long remaining = next_heartbeat - now;

        if (remaining < 0) {
            remaining = 0;
        }

        struct timeval timeout;

        timeout.tv_sec = remaining / 1000;
        timeout.tv_usec = (remaining % 1000) * 1000;

        reply = amqp_consume_message(
            conn,
            &envelope,
            &timeout,
            0
        );

        if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION &&
            reply.library_error == AMQP_STATUS_TIMEOUT) {

            if (heartbeat_sender != NULL) {
                heartbeat_sender(id, conn);
            } else {
                rabbitmq_send_heartbeat_on_connection(conn, id);
            }

            next_heartbeat =
                get_time_ms() + heartbeat_interval_ms;

            continue;
        }

        if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
            if (*running) {
                log_rpc_error("consume message", reply);
            }

            break;
        }

        char message[MESSAGE_MAX_SIZE];

        size_t message_size = envelope.message.body.len;

        if (message_size >= sizeof(message)) {
            message_size = sizeof(message) - 1;
        }

        memcpy(
            message,
            envelope.message.body.bytes,
            message_size
        );

        message[message_size] = '\0';

        printf(
            "Worker %d received: %s\n",
            id,
            message
        );

        int new_interval;

        if (message_parse_heartbit(message, &new_interval) == 0) {
            heartbeat_interval_ms = new_interval;

            next_heartbeat =
                get_time_ms() + heartbeat_interval_ms;

            printf(
                "Worker %d: heartbeat interval set to %d ms\n",
                id,
                heartbeat_interval_ms
            );
        }
        else {
            handler(id, message, running);
        }

        amqp_basic_ack(
            conn,
            RABBITMQ_CHANNEL,
            envelope.delivery_tag,
            0
        );

        amqp_destroy_envelope(&envelope);

        if (*running && get_time_ms() >= next_heartbeat) {
            if (heartbeat_sender != NULL) {
                heartbeat_sender(id, conn);
            } else {
                rabbitmq_send_heartbeat_on_connection(conn, id);
            }

            next_heartbeat =
                get_time_ms() + heartbeat_interval_ms;
        }
    }

    rabbitmq_disconnect(conn, true, true);

    return 0;
}

int rabbitmq_open_heartbeat_consumer(void) {
    if (heartbeat_consumer_conn != NULL) {
        return 0;
    }

    heartbeat_consumer_conn = rabbitmq_connect_and_open_channel();

    if (heartbeat_consumer_conn == NULL) {
        return -1;
    }

    if (rabbitmq_declare_durable_queue(
            heartbeat_consumer_conn,
            MANAGER_REPLY_QUEUE
        ) != 0) {

        rabbitmq_disconnect(heartbeat_consumer_conn, true, true);
        heartbeat_consumer_conn = NULL;
        return -1;
    }

    amqp_basic_consume(
        heartbeat_consumer_conn,
        RABBITMQ_CHANNEL,
        amqp_cstring_bytes(MANAGER_REPLY_QUEUE),
        amqp_empty_bytes,
        0,
        0,
        0,
        amqp_empty_table
    );

    amqp_rpc_reply_t reply =
        amqp_get_rpc_reply(heartbeat_consumer_conn);

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("open heartbeat consumer", reply);
        rabbitmq_disconnect(heartbeat_consumer_conn, true, true);
        heartbeat_consumer_conn = NULL;
        return -1;
    }

    return 0;
}

int rabbitmq_get_heartbeat_fd(void) {
    if (heartbeat_consumer_conn == NULL) {
        return -1;
    }

    return amqp_get_sockfd(heartbeat_consumer_conn);
}

int rabbitmq_receive_heartbeat_nonblock(int *worker_id) {
    if (worker_id == NULL || heartbeat_consumer_conn == NULL) {
        return -1;
    }

    amqp_envelope_t envelope;
    amqp_rpc_reply_t reply;
    struct timeval timeout = { 0, 0 };

    amqp_maybe_release_buffers(heartbeat_consumer_conn);

    reply = amqp_consume_message(
        heartbeat_consumer_conn,
        &envelope,
        &timeout,
        0
    );

    if (reply.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION &&
        reply.library_error == AMQP_STATUS_TIMEOUT) {

        return 0;
    }

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        log_rpc_error("receive heartbeat", reply);
        return -1;
    }

    char buffer[MESSAGE_MAX_SIZE];

    size_t size = envelope.message.body.len;

    if (size >= sizeof(buffer)) {
        size = sizeof(buffer) - 1;
    }

    memcpy(buffer, envelope.message.body.bytes, size);
    buffer[size] = '\0';

    int id;
    int result = 0;

    if (message_parse_heartbeat(buffer, &id) == 0) {
        *worker_id = id;
        result = 1;
    }

    amqp_basic_ack(
        heartbeat_consumer_conn,
        RABBITMQ_CHANNEL,
        envelope.delivery_tag,
        0
    );

    amqp_destroy_envelope(&envelope);

    return result;
}

void rabbitmq_close_heartbeat_consumer(void) {
    if (heartbeat_consumer_conn != NULL) {
        rabbitmq_disconnect(heartbeat_consumer_conn, true, true);
        heartbeat_consumer_conn = NULL;
    }
}
