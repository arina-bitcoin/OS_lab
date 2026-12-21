#include "scheduler.h"

#include "barrier_manager.h"
#include "job_executor.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Scheduler Scheduler;

typedef struct {
    Scheduler *scheduler;
    size_t index;
} WorkerArg;

struct Scheduler {
    JobGraph *graph;
    BarrierManager barriers;

    pthread_mutex_t mutex;       
    pthread_cond_t changed;   

    atomic_bool cancel;      

    size_t running;            
    size_t completed;      

    SchedulerResult result;
    char message[256];

    pthread_t *threads;
    bool *started;             
    WorkerArg *args;
};

static void set_failure(Scheduler *s, SchedulerResult result,
                        const char *fmt, const char *arg)
{
    if (s->result == SCHEDULER_OK) {
        s->result = result;
        snprintf(s->message, sizeof(s->message), fmt, arg);
    }
    atomic_store(&s->cancel, true);
}

static int cancel_requested(void *context)
{
    Scheduler *s = context;

    return atomic_load(&s->cancel) ? 1 : 0;
}

static const Job *find_job(const JobGraph *graph, const char *id)
{
    for (size_t i = 0; i < graph->job_count; i++) {
        if (strcmp(graph->jobs[i].id, id) == 0) {
            return &graph->jobs[i];
        }
    }

    return NULL;
}

static bool dependencies_completed(const Scheduler *s, const Job *job)
{
    for (size_t i = 0; i < job->dependency_count; i++) {
        const Job *dep = find_job(s->graph, job->depends_on[i]);

        if (dep == NULL || dep->status != JOB_COMPLETED) {
            return false;
        }
    }

    return true;
}

static void *worker_main(void *arg)
{
    WorkerArg *worker = arg;
    Scheduler *s = worker->scheduler;
    Job *job = &s->graph->jobs[worker->index];

    JobExecResult exec_result = job_execute(job, cancel_requested, s);

    pthread_mutex_lock(&s->mutex);

    if (exec_result == JOB_EXEC_OK) {
        job->status = JOB_COMPLETED;
        s->completed++;
        barrier_manager_mark_completed(&s->barriers, job->barrier_name);
        printf("[scheduler] completed: %s\n", job->id);
    } else if (exec_result == JOB_EXEC_FAILED) {
        job->status = JOB_FAILED;
        set_failure(s, SCHEDULER_JOB_FAILED,
                    "Job '%s' failed, DAG execution stopped", job->id);
        printf("[scheduler] FAILED: %s\n", job->id);
    } else {
        job->status = JOB_PENDING;
        printf("[scheduler] cancelled: %s\n", job->id);
    }
    fflush(stdout);

    s->running--;
    pthread_cond_broadcast(&s->changed);
    pthread_mutex_unlock(&s->mutex);

    return NULL;
}

static void launch_ready_jobs(Scheduler *s)
{
    JobGraph *graph = s->graph;

    for (size_t i = 0; i < graph->job_count; i++) {
        if (s->running >= graph->max_parallel_jobs) {
            return;
        }

        Job *job = &graph->jobs[i];

        if (job->status != JOB_PENDING ||
            !dependencies_completed(s, job) ||
            !barrier_manager_can_start(&s->barriers, graph, job)) {
            continue;
        }

        job->status = JOB_RUNNING;
        s->running++;
        s->args[i].scheduler = s;
        s->args[i].index = i;

        if (pthread_create(&s->threads[i], NULL, worker_main,
                           &s->args[i]) != 0) {
            job->status = JOB_PENDING;
            s->running--;
            set_failure(s, SCHEDULER_ERROR,
                        "Cannot create thread for job '%s'", job->id);
            return;
        }

        s->started[i] = true;
        printf("[scheduler] started: %s\n", job->id);
        fflush(stdout);
    }
}

static int scheduler_init(Scheduler *s, JobGraph *graph)
{
    memset(s, 0, sizeof(*s));
    s->graph = graph;
    atomic_init(&s->cancel, false);
    s->result = SCHEDULER_OK;

    if (barrier_manager_init(&s->barriers, graph) != 0) {
        return -1;
    }

    s->threads = calloc(graph->job_count, sizeof(pthread_t));
    s->started = calloc(graph->job_count, sizeof(bool));
    s->args = calloc(graph->job_count, sizeof(WorkerArg));

    if (s->threads == NULL || s->started == NULL || s->args == NULL) {
        goto fail;
    }

    if (pthread_mutex_init(&s->mutex, NULL) != 0) {
        goto fail;
    }

    if (pthread_cond_init(&s->changed, NULL) != 0) {
        pthread_mutex_destroy(&s->mutex);
        goto fail;
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        graph->jobs[i].status = JOB_PENDING;
    }

    return 0;

fail:
    free(s->threads);
    free(s->started);
    free(s->args);
    barrier_manager_destroy(&s->barriers);
    return -1;
}

static void scheduler_destroy(Scheduler *s)
{
    pthread_cond_destroy(&s->changed);
    pthread_mutex_destroy(&s->mutex);
    barrier_manager_destroy(&s->barriers);
    free(s->threads);
    free(s->started);
    free(s->args);
}

SchedulerResult scheduler_run(JobGraph *graph,
                              char *error_message,
                              size_t error_message_size)
{
    if (error_message != NULL && error_message_size > 0) {
        error_message[0] = '\0';
    }

    if (graph == NULL || graph->jobs == NULL || graph->job_count == 0 ||
        graph->max_parallel_jobs == 0) {
        if (error_message != NULL && error_message_size > 0) {
            snprintf(error_message, error_message_size, "Invalid graph");
        }
        return SCHEDULER_ERROR;
    }

    Scheduler s;

    if (scheduler_init(&s, graph) != 0) {
        if (error_message != NULL && error_message_size > 0) {
            snprintf(error_message, error_message_size,
                     "Cannot initialize scheduler");
        }
        return SCHEDULER_ERROR;
    }

    pthread_mutex_lock(&s.mutex);

    while (!atomic_load(&s.cancel) && s.completed < graph->job_count) {
        launch_ready_jobs(&s);

        if (atomic_load(&s.cancel)) {
            break;
        }

        if (s.running == 0) {
            set_failure(&s, SCHEDULER_DEADLOCK,
                        "Deadlock: remaining jobs can never start%s", "");
            break;
        }

        pthread_cond_wait(&s.changed, &s.mutex);
    }

    while (s.running > 0) {
        pthread_cond_wait(&s.changed, &s.mutex);
    }

    pthread_mutex_unlock(&s.mutex);

    for (size_t i = 0; i < graph->job_count; i++) {
        if (s.started[i]) {
            pthread_join(s.threads[i], NULL);
        }
    }

    SchedulerResult result = s.result;

    if (result != SCHEDULER_OK && error_message != NULL &&
        error_message_size > 0) {
        snprintf(error_message, error_message_size, "%s", s.message);
    }

    scheduler_destroy(&s);
    return result;
}
