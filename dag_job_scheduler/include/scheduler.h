#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "job.h"
#include <stddef.h>

typedef enum {
    SCHEDULER_OK = 0,        /* все задачи завершены успешно */
    SCHEDULER_JOB_FAILED,    /* какая-то задача упала, DAG остановлен */
    SCHEDULER_DEADLOCK,      /* ни одна задача не может стартовать */
    SCHEDULER_ERROR          /* ошибка ресурсов (память, потоки) */
} SchedulerResult;

/*
 * Выполняет граф. Блокируется до завершения всех задач
 * (или до остановки из-за ошибки).
 *
 * Граф должен быть уже проверен graph_validate().
 * Статусы задач в graph обновляются по ходу работы.
 * В error_message пишется описание причины неуспеха (может быть NULL).
 */
SchedulerResult scheduler_run(JobGraph *graph,
                              char *error_message,
                              size_t error_message_size);

#endif
