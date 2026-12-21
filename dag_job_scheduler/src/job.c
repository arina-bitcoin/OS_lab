#include "job.h"

#include <stdlib.h>
#include <string.h>

char *job_strdup(const char *s)
{
    if (s == NULL) {
        return NULL;
    }

    size_t len = strlen(s) + 1;
    char *copy = malloc(len);

    if (copy != NULL) {
        memcpy(copy, s, len);
    }

    return copy;
}

void job_free(Job *job)
{
    if (job == NULL) {
        return;
    }

    free(job->id);
    free(job->message);
    free(job->barrier_name);

    for (size_t i = 0; i < job->dependency_count; i++) {
        free(job->depends_on[i]);
    }
    free(job->depends_on);

    memset(job, 0, sizeof(*job));
}

void job_graph_free(JobGraph *graph)
{
    if (graph == NULL) {
        return;
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        job_free(&graph->jobs[i]);
    }
    free(graph->jobs);

    graph->jobs = NULL;
    graph->job_count = 0;
    graph->max_parallel_jobs = 0;
}
