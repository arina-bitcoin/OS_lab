#include "config_parser.h"
#include "test_util.h"

#include <string.h>

int main(void)
{
    JobGraph graph;
    char error[256];

    /* Корректный файл. */
    CHECK(config_load(CONFIG_PATH("valid.yaml"), &graph,
                      error, sizeof(error)) == 0);
    CHECK(graph.job_count == 5);
    CHECK(graph.max_parallel_jobs == 3);

    if (graph.job_count == 5) {
        CHECK(strcmp(graph.jobs[0].id, "job_1") == 0);
        CHECK(graph.jobs[0].type == JOB_TYPE_SLEEP);
        CHECK(graph.jobs[0].duration_ms == 1000);
        CHECK(graph.jobs[0].dependency_count == 0);

        CHECK(graph.jobs[2].type == JOB_TYPE_WRITE);
        CHECK(strcmp(graph.jobs[2].message, "Job 3 completed") == 0);
        CHECK(graph.jobs[2].dependency_count == 2);
        CHECK(strcmp(graph.jobs[2].depends_on[1], "job_2") == 0);
        CHECK(graph.jobs[2].barrier_name != NULL);
        CHECK(strcmp(graph.jobs[2].barrier_name, "group_1") == 0);
        CHECK(graph.jobs[0].barrier_name == NULL);
        CHECK(graph.jobs[0].status == JOB_PENDING);
    }
    job_graph_free(&graph);

    /* Несуществующий файл. */
    CHECK(config_load(CONFIG_PATH("no_such_file.yaml"), &graph,
                      error, sizeof(error)) == -1);

    /* Неизвестный тип задачи. */
    CHECK(config_load(CONFIG_PATH("bad_type.yaml"), &graph,
                      error, sizeof(error)) == -1);
    CHECK(graph.job_count == 0);

    return TEST_RESULT();
}
