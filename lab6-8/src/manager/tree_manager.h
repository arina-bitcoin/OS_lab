#ifndef TREE_MANAGER_H
#define TREE_MANAGER_H

#include <sys/types.h>

typedef struct {
    int id;
    pid_t pid;
    int parent_id;
} Node;

int tree_add_node(int id, pid_t pid, int parent_id);

int tree_remove_node(int id);

int tree_find_node(int id);

int tree_get_count(void);

const Node *tree_get_node(int index);

void tree_clear(void);

#endif
