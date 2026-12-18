#include "message.h"

#include <stdio.h>
#include <string.h>

int message_format_heartbeat(char *buffer, size_t size, int worker_id) {
    if (buffer == NULL || size == 0) {
        return -1;
    }

    int result = snprintf(
        buffer,
        size,
        "HEARTBEAT %d",
        worker_id
    );

    return (result > 0 && (size_t)result < size) ? 0 : -1;
}

int message_format_heartbit(
    char *buffer,
    size_t size,
    int interval_ms
) {
    if (buffer == NULL || size == 0) {
        return -1;
    }

    int result = snprintf(
        buffer,
        size,
        "HEARTBIT %d",
        interval_ms
    );

    return (result > 0 && (size_t)result < size) ? 0 : -1;
}

int message_parse_heartbeat(const char *message, int *worker_id) {
    if (message == NULL || worker_id == NULL) {
        return -1;
    }

    int id;

    if (sscanf(message, "HEARTBEAT %d", &id) == 1 && id > 0) {
        *worker_id = id;
        return 0;
    }

    return -1;
}

int message_parse_heartbit(const char *message, int *interval_ms) {
    if (message == NULL || interval_ms == NULL) {
        return -1;
    }

    int interval;

    if (sscanf(message, "HEARTBIT %d", &interval) == 1 && interval > 0) {
        *interval_ms = interval;
        return 0;
    }

    return -1;
}
