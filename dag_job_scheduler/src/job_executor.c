#include "job_executor.h"

#include <stdio.h>
#include <time.h>

#define CANCEL_POLL_INTERVAL_MS 10u

static void sleep_ms(unsigned int ms)
{
    struct timespec ts;

    ts.tv_sec = (time_t)(ms / 1000u);
    ts.tv_nsec = (long)(ms % 1000u) * 1000000L;

    nanosleep(&ts, NULL);
}

static long long now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000L;
}

static int cancelled(JobCancelFn fn, void *ctx)
{
    return fn != NULL && fn(ctx) != 0;
}

static JobExecResult run_sleep(const Job *job, JobCancelFn fn, void *ctx)
{
    long long deadline = now_ms() + (long long)job->duration_ms;

    for (;;) {
        if (cancelled(fn, ctx)) {
            return JOB_EXEC_CANCELLED;
        }

        long long left = deadline - now_ms();
        if (left <= 0) {
            return JOB_EXEC_OK;
        }

        unsigned int step = left < (long long)CANCEL_POLL_INTERVAL_MS
                                ? (unsigned int)left
                                : CANCEL_POLL_INTERVAL_MS;
        sleep_ms(step);
    }
}

JobExecResult job_execute(const Job *job,
                          JobCancelFn is_cancelled,
                          void *cancel_context)
{
    if (job == NULL) {
        return JOB_EXEC_FAILED;
    }

    if (cancelled(is_cancelled, cancel_context)) {
        return JOB_EXEC_CANCELLED;
    }

    switch (job->type) {
    case JOB_TYPE_SLEEP:
        return run_sleep(job, is_cancelled, cancel_context);

    case JOB_TYPE_WRITE:
        printf("[%s] %s\n", job->id,
               job->message != NULL ? job->message : "");
        fflush(stdout);
        return JOB_EXEC_OK;

    case JOB_TYPE_FAIL:
        return JOB_EXEC_FAILED;
    }

    return JOB_EXEC_FAILED;
}
