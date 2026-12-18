#ifndef MESSAGE_H
#define MESSAGE_H

#include <stddef.h>

int message_format_heartbeat(char *buffer, size_t size, int worker_id);

int message_format_heartbit(
    char *buffer,
    size_t size,
    int interval_ms
);

int message_parse_heartbeat(const char *message, int *worker_id);

int message_parse_heartbit(const char *message, int *interval_ms);

#endif
