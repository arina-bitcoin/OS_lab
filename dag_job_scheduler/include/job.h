#ifndef JOB_H
#define JOB_H

#include <stddef.h>

typedef enum {
    JOB_TYPE_SLEEP,
    JOB_TYPE_WRITE,
    JOB_TYPE_FAIL
} JobType;

typedef enum {
    JOB_PENDING,
    JOB_READY,
    JOB_RUNNING,
    JOB_COMPLETED,
    JOB_FAILED
} JobStatus;

typedef struct {
    char *id;
    JobType type;
    unsigned int duration_ms;
    char *message;
    char **depends_on;
    size_t dependency_count;
    char *barrier_name;
    JobStatus status;
} Job;

typedef struct {
    Job *jobs;
    size_t job_count;
    unsigned int max_parallel_jobs;
} JobGraph;

/* Копия строки в куче (аналог strdup, но без зависимости от POSIX). */
char *job_strdup(const char *s);

/* Освобождает поля одной задачи (саму структуру Job не освобождает). */
void job_free(Job *job);

/* Освобождает все задачи графа и обнуляет структуру. */
void job_graph_free(JobGraph *graph);

#endif
