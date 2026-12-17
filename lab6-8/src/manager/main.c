#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#define MAX_NODES 100

typedef struct {
    int id;
    pid_t pid;
    int parent_id;
} Node;

Node nodes[MAX_NODES];
int node_count = 0;

int find_node(int id) {

    for (int i = 0; i < node_count; i++) {
        if (nodes[i].id == id) {
            return i;
        }
    }

    return -1;
}

void create_node(int id, int parent_id) {

    if (node_count >= MAX_NODES) {
        printf("Error: Maximum nodes reached\n");
        return;
    }

    if (find_node(id) != -1) {
        printf("Error: Already exists\n");
        return;
    }

    if (parent_id != -1 && find_node(parent_id) == -1) {
        printf("Error: Parent not found\n");
        return;
    }

    char id_str[16];
    snprintf(id_str, sizeof(id_str), "%d", id);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        execl("./worker", "worker", id_str, (char *)NULL);

        perror("execl");
        _exit(1);
    }

    nodes[node_count].id = id;
    nodes[node_count].pid = pid;
    nodes[node_count].parent_id = parent_id;

    node_count++;

    printf("Ok: %d\n", pid);
}

void shutdown_nodes(void) {

    for (int i = 0; i < node_count; i++) {
        kill(nodes[i].pid, SIGTERM);
    }

    for (int i = 0; i < node_count; i++) {
        waitpid(nodes[i].pid, NULL, 0);
    }
}

int main(void) {

    char command[256];

    printf("Manager started. PID: %d\n", getpid());

    while (1) {

        printf("> ");
        fflush(stdout);

        if (fgets(command, sizeof(command), stdin) == NULL) {
            break;
        }

        int id, parent_id;

        if (sscanf(command, "create %d %d",
                   &id, &parent_id) == 2) {
            create_node(id, parent_id);

        } else if (strncmp(command, "exit", 4) == 0) {
            break;
        } else {
            printf("Error: Unknown command\n");
        }
    }

    shutdown_nodes();
    printf("Manager stopped\n");

    return 0;
}
