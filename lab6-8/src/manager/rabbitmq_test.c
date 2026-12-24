
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>

int main(void) {
    // Создаём соединение с RabbitMQ
    amqp_connection_state_t connection = amqp_new_connection();

    // Создаём TCP-сокет
    amqp_socket_t *socket = amqp_tcp_socket_new(connection);

    if (socket == NULL) {
        printf("Error: cannot create socket\n");
        amqp_destroy_connection(connection);
        return 1;
    }

    // Подключаемся к локальному RabbitMQ
    int status = amqp_socket_open(socket, "localhost", 5672);

    if (status != AMQP_STATUS_OK) {
        printf("Error: cannot connect to RabbitMQ: %s\n",
               amqp_error_string2(status));

        amqp_destroy_connection(connection);
        return 1;
    }

    // Авторизация
    amqp_rpc_reply_t reply = amqp_login(
        connection,
        "/",
        0,
        131072,
        0,
        AMQP_SASL_METHOD_PLAIN,
        "guest",
        "guest"
    );

    if (reply.reply_type != AMQP_RESPONSE_NORMAL) {
        printf("Error: RabbitMQ login failed\n");
        amqp_destroy_connection(connection);
        return 1;
    }

    printf("Successfully connected to RabbitMQ!\n");

    // Закрываем соединение
    amqp_channel_close(connection, 1, AMQP_REPLY_SUCCESS);
    amqp_connection_close(connection, AMQP_REPLY_SUCCESS);
    amqp_destroy_connection(connection);

    return 0;
}
