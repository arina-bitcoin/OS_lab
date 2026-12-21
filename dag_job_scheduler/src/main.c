#include "config_parser.h"
#include "graph_validator.h"
#include "job.h"
#include "scheduler.h"

#include <stdio.h>

enum {
    EXIT_OK = 0,
    EXIT_USAGE = 1,
    EXIT_CONFIG = 2,
    EXIT_EXECUTION = 3
};

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <config.yaml>\n", argv[0]);
        return EXIT_USAGE;
    }

    JobGraph graph;
    char error[256];

    if (config_load(argv[1], &graph, error, sizeof(error)) != 0) {
        fprintf(stderr, "Config error: %s\n", error);
        return EXIT_CONFIG;
    }

    printf("Loaded %zu jobs, max_parallel_jobs = %u\n",
           graph.job_count, graph.max_parallel_jobs);

    if (graph_validate(&graph, error, sizeof(error)) != 0) {
        fprintf(stderr, "Graph validation error: %s\n", error);
        job_graph_free(&graph);
        return EXIT_CONFIG;
    }

    printf("Graph is valid, starting execution\n");

    SchedulerResult result = scheduler_run(&graph, error, sizeof(error));

    job_graph_free(&graph);

    if (result != SCHEDULER_OK) {
        fprintf(stderr, "Execution error: %s\n", error);
        return EXIT_EXECUTION;
    }

    printf("All jobs completed successfully\n");
    return EXIT_OK;
}
