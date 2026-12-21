#include "graph_validator.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int find_job_index(const JobGraph *graph, const char *job_id)
{
    for (size_t i = 0; i < graph->job_count; i++) {
        if (strcmp(graph->jobs[i].id, job_id) == 0) {
            return (int)i;
        }
    }

    return -1;
}

static int validate_unique_ids(const JobGraph *graph,
                               char *error_message,
                               size_t error_message_size)
{
    for (size_t i = 0; i < graph->job_count; i++) {
        for (size_t j = i + 1; j < graph->job_count; j++) {
            if (strcmp(graph->jobs[i].id, graph->jobs[j].id) == 0) {
                snprintf(error_message, error_message_size,
                         "Duplicate job ID: %s", graph->jobs[i].id);
                return -1;
            }
        }
    }

    return 0;
}

static int validate_dependencies(const JobGraph *graph,
                                 char *error_message,
                                 size_t error_message_size)
{
    for (size_t i = 0; i < graph->job_count; i++) {
        const Job *job = &graph->jobs[i];

        for (size_t j = 0; j < job->dependency_count; j++) {
            if (find_job_index(graph, job->depends_on[j]) < 0) {
                snprintf(error_message, error_message_size,
                         "Job '%s' depends on unknown job '%s'",
                         job->id, job->depends_on[j]);
                return -1;
            }

            if (strcmp(job->id, job->depends_on[j]) == 0) {
                snprintf(error_message, error_message_size,
                         "Job '%s' depends on itself", job->id);
                return -1;
            }
        }
    }

    return 0;
}

static int validate_acyclic(const JobGraph *graph,
                            char *error_message,
                            size_t error_message_size)
{
    size_t *dependency_counts = calloc(
        graph->job_count, sizeof(size_t));

    size_t *queue = calloc(
        graph->job_count, sizeof(size_t));

    if (dependency_counts == NULL || queue == NULL) {
        free(dependency_counts);
        free(queue);

        snprintf(error_message, error_message_size,
                 "Memory allocation failed during cycle validation");

        return -1;
    }

    size_t queue_start = 0;
    size_t queue_end = 0;

    for (size_t i = 0; i < graph->job_count; i++) {
        dependency_counts[i] = graph->jobs[i].dependency_count;

        if (dependency_counts[i] == 0) {
            queue[queue_end++] = i;
        }
    }

    size_t processed_count = 0;

    while (queue_start < queue_end) {

        size_t current_index = queue[queue_start++];

        const Job *current_job = &graph->jobs[current_index];

        processed_count++;
        for (size_t i = 0; i < graph->job_count; i++) {

            const Job *dependent_job = &graph->jobs[i];

            for (size_t j = 0;
                 j < dependent_job->dependency_count;
                 j++) {

                if (strcmp(dependent_job->depends_on[j],
                           current_job->id) == 0) {

                    dependency_counts[i]--;
                    if (dependency_counts[i] == 0) {
                        queue[queue_end++] = i;
                    }
                }
            }
        }
    }

    free(dependency_counts);
    free(queue);
    if (processed_count != graph->job_count) {

        snprintf(error_message, error_message_size,
                 "Cycle detected in job dependency graph");

        return -1;
    }

    return 0;
}

static size_t uf_find(size_t *parent, size_t x)
{
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }

    return x;
}

static int validate_connected(const JobGraph *graph,
                              char *error_message,
                              size_t error_message_size)
{
    size_t *parent = malloc(graph->job_count * sizeof(size_t));

    if (parent == NULL) {
        snprintf(error_message, error_message_size,
                 "Memory allocation failed during connectivity validation");
        return -1;
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        parent[i] = i;
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        const Job *job = &graph->jobs[i];

        for (size_t j = 0; j < job->dependency_count; j++) {
            int dep = find_job_index(graph, job->depends_on[j]);

            if (dep < 0) {
                continue; 
            }

            size_t root_a = uf_find(parent, i);
            size_t root_b = uf_find(parent, (size_t)dep);

            if (root_a != root_b) {
                parent[root_a] = root_b;
            }
        }
    }

    size_t root_of_first = uf_find(parent, 0);

    for (size_t i = 1; i < graph->job_count; i++) {
        if (uf_find(parent, i) != root_of_first) {
            snprintf(error_message, error_message_size,
                     "Graph is not connected: job '%s' is not linked "
                     "to job '%s'",
                     graph->jobs[i].id, graph->jobs[0].id);
            free(parent);
            return -1;
        }
    }

    free(parent);
    return 0;
}

static int validate_start_and_end(const JobGraph *graph,
                                  char *error_message,
                                  size_t error_message_size)
{
    bool *is_dependency = calloc(graph->job_count, sizeof(bool));

    if (is_dependency == NULL) {
        snprintf(error_message, error_message_size,
                 "Memory allocation failed during start/end validation");
        return -1;
    }

    bool has_start = false;
    bool has_end = false;

    for (size_t i = 0; i < graph->job_count; i++) {
        const Job *job = &graph->jobs[i];

        if (job->dependency_count == 0) {
            has_start = true;
        }

        for (size_t j = 0; j < job->dependency_count; j++) {
            int dep = find_job_index(graph, job->depends_on[j]);

            if (dep >= 0) {
                is_dependency[dep] = true;
            }
        }
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        if (!is_dependency[i]) {
            has_end = true;
            break;
        }
    }

    free(is_dependency);

    if (!has_start) {
        snprintf(error_message, error_message_size,
                 "Graph has no start jobs (every job has dependencies)");
        return -1;
    }

    if (!has_end) {
        snprintf(error_message, error_message_size,
                 "Graph has no final jobs (every job is a dependency "
                 "of another job)");
        return -1;
    }

    return 0;
}

int graph_validate(const JobGraph *graph,
                   char *error_message,
                   size_t error_message_size)
{
    if (graph == NULL || graph->jobs == NULL ||
        graph->job_count == 0 ||
        error_message == NULL || error_message_size == 0) {
        return -1;
    }

    error_message[0] = '\0';

    if (validate_unique_ids(graph, error_message,
                            error_message_size) != 0) {
        return -1;
    }

    if (validate_dependencies(graph, error_message,
                              error_message_size) != 0) {
        return -1;
    }

    if (validate_acyclic(graph, error_message,
                         error_message_size) != 0) {
        return -1;
    }

    if (validate_connected(graph, error_message,
                           error_message_size) != 0) {
        return -1;
    }

    if (validate_start_and_end(graph, error_message,
                               error_message_size) != 0) {
        return -1;
    }

    return 0;
}
