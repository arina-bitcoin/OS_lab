
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <errno.h>
#include <time.h>

#include "command_parser.h"
#include "heartbeat_monitor.h"
#include "process_manager.h"
#include "rabbitmq_client.h"
#include "tree_manager.h"

static long long get_time_ms(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000LL
         + ts.tv_nsec / 1000000LL;
}

static void receive_heartbeats(void) {
    int worker_id;
    int result;

    while ((result = rabbitmq_receive_heartbeat_nonblock(&worker_id)) > 0) {
        int index = tree_find_node(worker_id);

        if (index != -1) {
            heartbeat_update(worker_id);
            printf("Manager: heartbeat received from node %d\n", worker_id);
        }
    }

    if (result < 0) {
        fprintf(stderr, "Manager: failed to receive heartbeat\n");
    }
}

static void check_heartbeat_timeouts(void) {
    if (!heartbeat_is_enabled()) {
        return;
    }

    long long now = get_time_ms();

    for (int i = 0; i < tree_get_count();) {
        const Node *node = tree_get_node(i);

        if (node == NULL) {
            i++;
            continue;
        }

        if (heartbeat_check_timeout(node->id, now)) {
            printf(
                "Heartbit: node %d is unavailable now\n",
                node->id
            );

            kill(node->pid, SIGTERM);
            waitpid(node->pid, NULL, 0);

            heartbeat_remove_node(node->id);
            tree_remove_node(node->id);
        } else {
            i++;
        }
    }
}

static void execute_command(int id, const char *message) {
    if (tree_find_node(id) == -1) {
        printf("Error: Node not found\n");
        return;
    }

    if (rabbitmq_send_to_worker(id, message) == 0) {
        printf("Ok\n");
    } else {
        printf("Error: Cannot send message\n");
    }
}

static void configure_heartbeat(int interval) {
    if (interval <= 0) {
        printf("Error: Heartbeat interval must be positive\n");
        return;
    }

    heartbeat_set_interval(interval);
    heartbeat_enable();

    for (int i = 0; i < tree_get_count(); i++) {
        const Node *node = tree_get_node(i);

        if (node == NULL) {
            continue;
        }

        heartbeat_update(node->id);
        process_send_heartbit(node->id, interval);
    }

    printf("Ok\n");
}

static int process_command(const Command *cmd) {
    switch (cmd->type) {
        case CMD_CREATE:
            process_create(cmd->id, cmd->parent_id);
            return 0;

        case CMD_EXEC:
            execute_command(cmd->id, cmd->message);
            return 0;

        case CMD_REMOVE:
            process_remove(cmd->id);
            return 0;

        case CMD_HEARTBIT:
            configure_heartbeat(cmd->interval);
            return 0;

        case CMD_EXIT:
            return 1;

        default:
            printf("Error: Unknown command\n");
            return 0;
    }
}

int main(void) {
    if (rabbitmq_open_heartbeat_consumer() != 0) {
        fprintf(stderr, "Manager: cannot open heartbeat consumer\n");
        return 1;
    }

    heartbeat_monitor_init();

    printf("Manager started. PID: %d\n", getpid());

    int rabbitmq_fd = rabbitmq_get_heartbeat_fd();
    int running = 1;

    while (running) {
        printf("> ");
        fflush(stdout);

        while (1) {
            fd_set readfds;

            FD_ZERO(&readfds);
            FD_SET(STDIN_FILENO, &readfds);

            int max_fd = STDIN_FILENO;

            if (rabbitmq_fd >= 0) {
                FD_SET(rabbitmq_fd, &readfds);

                if (rabbitmq_fd > max_fd) {
                    max_fd = rabbitmq_fd;
                }
            }

            struct timeval timeout;
            timeout.tv_sec = 0;
            timeout.tv_usec = 500000;

            int result = select(
                max_fd + 1,
                &readfds,
                NULL,
                NULL,
                &timeout
            );

            process_check_dead();

            if (rabbitmq_fd >= 0 && FD_ISSET(rabbitmq_fd, &readfds)) {
                receive_heartbeats();
            }

            check_heartbeat_timeouts();

            if (result < 0) {
                if (errno == EINTR) {
                    continue;
                }

                perror("select");
                process_shutdown_all();
                rabbitmq_close_heartbeat_consumer();
                return 1;
            }

            if (result > 0 && FD_ISSET(STDIN_FILENO, &readfds)) {
                break;
            }
        }

        char line[256];

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        Command cmd;

        if (command_parse(line, &cmd) == 0) {
            running = !process_command(&cmd);
        } else {
            printf("Error: Unknown command\n");
        }
    }

    process_shutdown_all();
    rabbitmq_close_heartbeat_consumer();

    printf("Manager stopped\n");

    return 0;
}
