#ifndef GRAPH_VALIDATOR_H
#define GRAPH_VALIDATOR_H

#include "job.h"
#include <stddef.h>

int graph_validate(const JobGraph *graph,
                   char *error_message,
                   size_t error_message_size);

#endif
