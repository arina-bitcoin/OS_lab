#ifndef JOB_EXECUTOR_H
#define JOB_EXECUTOR_H

#include "job.h"

typedef enum {
    JOB_EXEC_OK = 0,
    JOB_EXEC_FAILED,
    JOB_EXEC_CANCELLED
} JobExecResult;

/*
 * Функция проверки отмены. Исполнитель вызывает её периодически
 * и ничего не знает о планировщике - только о этом колбэке.
 * Должна возвращать ненулевое значение, если выполнение нужно прервать.
 */
typedef int (*JobCancelFn)(void *context);

/*
 * Выполняет тело задачи в вызывающем потоке.
 * sleep  - ждёт duration_ms, регулярно проверяя отмену;
 * write  - печатает message;
 * fail   - сразу возвращает JOB_EXEC_FAILED.
 */
JobExecResult job_execute(const Job *job,
                          JobCancelFn is_cancelled,
                          void *cancel_context);

#endif
