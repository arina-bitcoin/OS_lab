
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;

void handle_signal(int signal) {
    (void)signal;
    running = 0;
}

int main(int argc, char *argv[]) {

    if (argc != 2) {
        fprintf(stderr, "Usage: worker <id>\n");
        return 1;
    }

    int node_id = atoi(argv[1]);

    signal(SIGTERM, handle_signal);
    signal(SIGINT, handle_signal);

    printf("Worker %d started. PID: %d\n",
           node_id, getpid());

    while (running) {
        pause();
    }

    printf("Worker %d stopped.\n", node_id);

    return 0;
}
