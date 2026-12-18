#include "heartbeat_monitor.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "config.h"

#define HEARTBEAT_TIMEOUT_MULTIPLIER 4

typedef struct {
    int node_id;
    long long last_time_ms;
} HeartbeatEntry;

static HeartbeatEntry entries[MAX_NODES];
static int entry_count = 0;
static int heartbeat_interval_ms = 1000;
static int heartbeat_enabled = 0;

static long long get_time_ms(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000LL
         + ts.tv_nsec / 1000000LL;
}

static int find_entry(int node_id) {
    for (int i = 0; i < entry_count; i++) {
        if (entries[i].node_id == node_id) {
            return i;
        }
    }

    return -1;
}

void heartbeat_monitor_init(void) {
    entry_count = 0;
    memset(entries, 0, sizeof(entries));
    heartbeat_interval_ms = 1000;
    heartbeat_enabled = 0;
}

void heartbeat_set_interval(int interval_ms) {
    if (interval_ms > 0) {
        heartbeat_interval_ms = interval_ms;
    }
}

int heartbeat_get_interval(void) {
    return heartbeat_interval_ms;
}

void heartbeat_enable(void) {
    heartbeat_enabled = 1;
}

int heartbeat_is_enabled(void) {
    return heartbeat_enabled;
}

void heartbeat_update(int node_id) {
    int index = find_entry(node_id);

    if (index != -1) {
        entries[index].last_time_ms = get_time_ms();
        return;
    }

    if (entry_count < MAX_NODES) {
        entries[entry_count].node_id = node_id;
        entries[entry_count].last_time_ms = get_time_ms();
        entry_count++;
    }
}

int heartbeat_check_timeout(int node_id, long long now) {
    if (!heartbeat_enabled) {
        return 0;
    }

    int index = find_entry(node_id);

    if (index == -1) {
        return 1;
    }

    if (now - entries[index].last_time_ms >
        (long long)HEARTBEAT_TIMEOUT_MULTIPLIER * heartbeat_interval_ms) {
        return 1;
    }

    return 0;
}

void heartbeat_remove_node(int node_id) {
    int index = find_entry(node_id);

    if (index == -1) {
        return;
    }

    for (int i = index; i < entry_count - 1; i++) {
        entries[i] = entries[i + 1];
    }

    entry_count--;
}
