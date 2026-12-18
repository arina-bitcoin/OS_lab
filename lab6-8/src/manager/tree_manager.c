#include "tree_manager.h"

#include <stdio.h>
#include <string.h>

#include "config.h"

static Node nodes[MAX_NODES];
static int node_count = 0;

int tree_add_node(int id, pid_t pid, int parent_id) {
    if (node_count >= MAX_NODES) {
        printf("Error: Maximum nodes reached\n");
        return -1;
    }

    if (id <= 0 || tree_find_node(id) != -1) {
        printf("Error: Already exists or invalid ID\n");
        return -1;
    }

    if (parent_id != -1 && tree_find_node(parent_id) == -1) {
        printf("Error: Parent not found\n");
        return -1;
    }

    nodes[node_count].id = id;
    nodes[node_count].pid = pid;
    nodes[node_count].parent_id = parent_id;

    node_count++;

    return node_count - 1;
}

int tree_remove_node(int id) {
    int index = tree_find_node(id);

    if (index == -1) {
        return -1;
    }

    for (int i = index; i < node_count - 1; i++) {
        nodes[i] = nodes[i + 1];
    }

    node_count--;

    return 0;
}

int tree_find_node(int id) {
    for (int i = 0; i < node_count; i++) {
        if (nodes[i].id == id) {
            return i;
        }
    }

    return -1;
}

int tree_get_count(void) {
    return node_count;
}

const Node *tree_get_node(int index) {
    if (index < 0 || index >= node_count) {
        return NULL;
    }

    return &nodes[index];
}

void tree_clear(void) {
    node_count = 0;
    memset(nodes, 0, sizeof(nodes));
}
