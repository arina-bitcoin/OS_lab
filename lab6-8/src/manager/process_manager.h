#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

void process_send_heartbit(int node_id, int interval_ms);

int process_create(int id, int parent_id);

int process_remove(int id);

void process_shutdown_all(void);

void process_check_dead(void);

#endif
