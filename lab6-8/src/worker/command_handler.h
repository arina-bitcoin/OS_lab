#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <signal.h>

void handle_worker_command(
    int id,
    const char *message,
    volatile sig_atomic_t *running
);

#endif