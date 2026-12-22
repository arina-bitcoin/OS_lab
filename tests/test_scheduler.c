#include "config_parser.h"
#include "scheduler.h"
#include "test_util.h"

#include <string.h>

/*
 * Загружает конфиг, запускает планировщик, возвращает результат
 * и время выполнения. Граф остаётся в graph (для проверки статусов).
 */
static SchedulerResult run_file(const char *path, JobGraph *graph,
                                long long *elapsed_ms)
{
    char error[256];

    if (config_load(path, graph, error, sizeof(error)) != 0) {
        fprintf(stderr, "cannot load %s: %s\n", path, error);
        return SCHEDULER_ERROR;
    }

    long long start = test_now_ms();
    SchedulerResult result = scheduler_run(graph, error, sizeof(error));

    *elapsed_ms = test_now_ms() - start;

    if (result != SCHEDULER_OK) {
        fprintf(stderr, "(scheduler message: %s)\n", error);
    }
    return result;
}

static int all_completed(const JobGraph *graph)
{
    for (size_t i = 0; i < graph->job_count; i++) {
        if (graph->jobs[i].status != JOB_COMPLETED) {
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    JobGraph graph;
    long long elapsed;

    /* 1. Полный успешный прогон примера из задания. */
    CHECK(run_file(CONFIG_PATH("valid.yaml"), &graph, &elapsed)
          == SCHEDULER_OK);
    CHECK(all_completed(&graph));
    CHECK(elapsed >= 1400 && elapsed < 2500);
    job_graph_free(&graph);

    /* 2. max_parallel_jobs = 2: четыре задачи по 300 мс -> две волны. */
    CHECK(run_file(CONFIG_PATH("parallel_2.yaml"), &graph, &elapsed)
          == SCHEDULER_OK);
    CHECK(all_completed(&graph));
    CHECK(elapsed >= 580 && elapsed < 1100);
    job_graph_free(&graph);

    /* 3. max_parallel_jobs = 4: все четыре параллельно -> одна волна. */
    CHECK(run_file(CONFIG_PATH("parallel_4.yaml"), &graph, &elapsed)
          == SCHEDULER_OK);
    CHECK(all_completed(&graph));
    CHECK(elapsed >= 280 && elapsed < 580);
    job_graph_free(&graph);

    /* 4. Барьер: c зависит от a, но ждёт и b (400 мс), затем 300 мс.
     *    Без барьера было бы ~400 мс, с барьером ~700 мс. */
    CHECK(run_file(CONFIG_PATH("barrier_wait.yaml"), &graph, &elapsed)
          == SCHEDULER_OK);
    CHECK(all_completed(&graph));
    CHECK(elapsed >= 680 && elapsed < 1200);
    job_graph_free(&graph);

    /* 5. Ошибка задачи: DAG останавливается, долгая задача прервана
     *    досрочно (5000 мс не отработаны), финальная не запущена. */
    CHECK(run_file(CONFIG_PATH("fail.yaml"), &graph, &elapsed)
          == SCHEDULER_JOB_FAILED);
    CHECK(elapsed < 1500);
    CHECK(graph.jobs[1].status == JOB_FAILED);
    CHECK(graph.jobs[0].status != JOB_COMPLETED);
    CHECK(graph.jobs[0].status != JOB_RUNNING);
    CHECK(graph.jobs[2].status == JOB_PENDING);
    job_graph_free(&graph);

    /* 6. Взаимная блокировка через барьер обнаруживается, а не зависает. */
    CHECK(run_file(CONFIG_PATH("barrier_deadlock.yaml"), &graph, &elapsed)
          == SCHEDULER_DEADLOCK);
    CHECK(elapsed < 1000);
    job_graph_free(&graph);

    /* 7. Неверные аргументы. */
    CHECK(scheduler_run(NULL, NULL, 0) == SCHEDULER_ERROR);

    return TEST_RESULT();
}
