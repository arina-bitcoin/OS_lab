#ifndef HEARTBEAT_MONITOR_H
#define HEARTBEAT_MONITOR_H

void heartbeat_monitor_init(void);

void heartbeat_set_interval(int interval_ms);

int heartbeat_get_interval(void);

void heartbeat_enable(void);

int heartbeat_is_enabled(void);

void heartbeat_update(int node_id);

int heartbeat_check_timeout(int node_id, long long now);

void heartbeat_remove_node(int node_id);

#endif
