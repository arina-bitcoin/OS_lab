#include "barrier_manager.h"
#include "config_parser.h"
#include "test_util.h"

int main(void)
{
    JobGraph graph;
    char error[256];
    BarrierManager manager;

    /* barrier_wait.yaml: a, b - в барьере g; c зависит от a; d - от b и c. */
    CHECK(config_load(CONFIG_PATH("barrier_wait.yaml"), &graph,
                      error, sizeof(error)) == 0);
    CHECK(graph.job_count == 4);

    CHECK(barrier_manager_init(&manager, &graph) == 0);
    CHECK(manager.barrier_count == 1);
    CHECK(manager.barriers[0].total == 2);

    const Job *a = &graph.jobs[0];
    const Job *c = &graph.jobs[2];
    const Job *d = &graph.jobs[3];

    CHECK(!barrier_manager_is_complete(&manager, "g"));
    CHECK(barrier_manager_is_complete(&manager, NULL));
    CHECK(barrier_manager_is_complete(&manager, "unknown_barrier"));

    /* Задача без зависимостей стартует всегда. */
    CHECK(barrier_manager_can_start(&manager, &graph, a));

    /* c зависит от члена барьера: ждёт весь барьер. */
    CHECK(!barrier_manager_can_start(&manager, &graph, c));

    barrier_manager_mark_completed(&manager, "g");   /* завершилась a */
    CHECK(!barrier_manager_is_complete(&manager, "g"));
    CHECK(!barrier_manager_can_start(&manager, &graph, c));
    CHECK(!barrier_manager_can_start(&manager, &graph, d));

    barrier_manager_mark_completed(&manager, "g");   /* завершилась b */
    CHECK(barrier_manager_is_complete(&manager, "g"));
    CHECK(barrier_manager_can_start(&manager, &graph, c));
    CHECK(barrier_manager_can_start(&manager, &graph, d));

    /* Лишний вызов не должен выводить счётчик за total. */
    barrier_manager_mark_completed(&manager, "g");
    CHECK(manager.barriers[0].completed == 2);

    barrier_manager_destroy(&manager);
    job_graph_free(&graph);

    /* valid.yaml: job_5 зависит от job_3 и job_4 (оба в group_1). */
    CHECK(config_load(CONFIG_PATH("valid.yaml"), &graph,
                      error, sizeof(error)) == 0);
    CHECK(barrier_manager_init(&manager, &graph) == 0);
    CHECK(barrier_manager_can_start(&manager, &graph, &graph.jobs[2]));
    CHECK(!barrier_manager_can_start(&manager, &graph, &graph.jobs[4]));
    barrier_manager_destroy(&manager);
    job_graph_free(&graph);

    return TEST_RESULT();
}
