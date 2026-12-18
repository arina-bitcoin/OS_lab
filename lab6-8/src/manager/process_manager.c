#include "process_manager.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#include "config.h"
#include "heartbeat_monitor.h"
#include "message.h"
#include "rabbitmq_client.h"
#include "tree_manager.h"

void process_send_heartbit(int node_id, int interval_ms) {
    char message[MESSAGE_MAX_SIZE];

    if (message_format_heartbit(
            message,
            sizeof(message),
            interval_ms
        ) != 0) {
        return;
    }

    if (rabbitmq_send_to_worker(node_id, message) != 0) {
        printf(
            "Warning: Cannot configure heartbeat for node %d\n",
            node_id
        );
    }
}

int process_create(int id, int parent_id) {
    int index = tree_add_node(id, 0, parent_id);

    if (index == -1) {
        return -1;
    }

    char id_str[16];

    snprintf(id_str, sizeof(id_str), "%d", id);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        tree_remove_node(id);
        return -1;
    }

    if (pid == 0) {
        execl(
            "./build/worker",
            "worker",
            id_str,
            (char *)NULL
        );

        perror("execl");
        _exit(1);
    }

    Node *node = (Node *)tree_get_node(index);

    if (node != NULL) {
        node->pid = pid;
    }

    heartbeat_update(id);

    printf("Ok: %d\n", pid);

    if (heartbeat_is_enabled()) {
        process_send_heartbit(id, heartbeat_get_interval());
    }

    return 0;
}

static void remove_node_fully(int index) {
    const Node *node = tree_get_node(index);

    if (node == NULL) {
        return;
    }

    int id = node->id;
    pid_t pid = node->pid;

    if (kill(pid, SIGTERM) == -1 && errno != ESRCH) {
        perror("kill");
        return;
    }

    while (waitpid(pid, NULL, 0) == -1) {
        if (errno == EINTR) {
            continue;
        }

        if (errno == ECHILD) {
            break;
        }

        perror("waitpid");
        return;
    }

    heartbeat_remove_node(id);
    tree_remove_node(id);

    printf("Ok\n");
}

int process_remove(int id) {
    int index = tree_find_node(id);

    if (index == -1) {
        printf("Error: Node not found\n");
        return -1;
    }

    remove_node_fully(index);

    return 0;
}

void process_shutdown_all(void) {
    int count = tree_get_count();

    for (int i = 0; i < count; i++) {
        const Node *node = tree_get_node(i);

        if (node != NULL) {
            kill(node->pid, SIGTERM);
        }
    }

    for (int i = 0; i < count; i++) {
        const Node *node = tree_get_node(i);

        if (node == NULL) {
            continue;
        }

        while (waitpid(node->pid, NULL, 0) == -1) {
            if (errno == EINTR) {
                continue;
            }

            break;
        }
    }

    tree_clear();
    heartbeat_monitor_init();
}

void process_check_dead(void) {
    for (int i = 0; i < tree_get_count();) {
        const Node *node = tree_get_node(i);

        if (node == NULL) {
            i++;
            continue;
        }

        int status;

        pid_t result = waitpid(node->pid, &status, WNOHANG);

        if (result == node->pid ||
            (result == -1 && errno == ECHILD)) {

            printf("Node %d is unavailable now\n", node->id);

            heartbeat_remove_node(node->id);
            tree_remove_node(node->id);
        } else {
            i++;
        }
    }
}
