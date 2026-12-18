
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

#include "rabbitmq_client.h"
#include "command_handler.h"
#include "heartbeat_sender.h"

static volatile sig_atomic_t running = 1;

static void handle_signal(int signal_number) {
    (void)signal_number;
    running = 0;
}

static int heartbeat_callback(int worker_id, void *context) {
    return heartbeat_sender_send(
        (amqp_connection_state_t)context,
        worker_id
    );
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: worker <id>\n");
        return 1;
    }

    char *endptr;
    long parsed_id = strtol(argv[1], &endptr, 10);

    if (*argv[1] == '\0' ||
        *endptr != '\0' ||
        parsed_id <= 0 ||
        parsed_id > 2147483647L) {
        fprintf(stderr, "Worker: invalid ID\n");
        return 1;
    }

    int node_id = (int)parsed_id;

    signal(SIGTERM, handle_signal);
    signal(SIGINT, handle_signal);

    printf(
        "Worker %d started. PID: %d\n",
        node_id,
        getpid()
    );

    fflush(stdout);

    int result = rabbitmq_receive_from_worker(
        node_id,
        &running,
        handle_worker_command,
        heartbeat_callback
    );

    if (result != 0 && running) {
        fprintf(
            stderr,
            "Worker %d: message receiver failed\n",
            node_id
        );
    }

    printf("Worker %d stopped.\n", node_id);

    return result == 0 ? 0 : 1;
}
