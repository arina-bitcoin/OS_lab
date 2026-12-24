#include <stdio.h>
#include <string.h>
#include <signal.h>

#include "protocol.h"
#include "timer.h"
#include "command_handler.h"

void handle_worker_command(
    int id,
    const char *message,
    volatile sig_atomic_t *running
) {
    if (strcmp(message, CMD_PING) == 0) {
        printf("Worker %d: PONG\n", id);
    }
    else if (strcmp(message, CMD_START) == 0 ||
             strcmp(message, "start") == 0) {
        timer_start();
        printf("Worker %d: timer started\n", id);
    }
    else if (strcmp(message, CMD_STOP) == 0 ||
             strcmp(message, "stop") == 0) {
        timer_stop();
        printf("Worker %d: timer stopped\n", id);
    }
    else if (strcmp(message, CMD_TIME) == 0 ||
             strcmp(message, "time") == 0) {
        printf(
            "Worker %d: time = %lld ms\n",
            id,
            timer_get_time()
        );
    }
    else if (strcmp(message, CMD_SHUTDOWN) == 0) {
        *running = 0;
        printf("Worker %d: shutdown requested\n", id);
    }
    else {
        printf(
            "Worker %d: unknown command: %s\n",
            id,
            message
        );
    }

    fflush(stdout);
}