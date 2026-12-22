#include "config_parser.h"
#include "graph_validator.h"
#include "test_util.h"

#include <string.h>

/* Загружает конфиг и проверяет граф. Возвращает результат graph_validate. */
static int validate_file(const char *path, char *error, size_t error_size)
{
    JobGraph graph;
    char load_error[256];

    if (config_load(path, &graph, load_error, sizeof(load_error)) != 0) {
        fprintf(stderr, "cannot load %s: %s\n", path, load_error);
        return 99;
    }

    int rc = graph_validate(&graph, error, error_size);

    job_graph_free(&graph);
    return rc;
}

int main(void)
{
    char error[256];

    CHECK(validate_file(CONFIG_PATH("valid.yaml"),
                        error, sizeof(error)) == 0);

    CHECK(validate_file(CONFIG_PATH("duplicate_id.yaml"),
                        error, sizeof(error)) == -1);
    CHECK(strstr(error, "Duplicate") != NULL);

    CHECK(validate_file(CONFIG_PATH("unknown_dep.yaml"),
                        error, sizeof(error)) == -1);
    CHECK(strstr(error, "unknown") != NULL);

    CHECK(validate_file(CONFIG_PATH("self_dep.yaml"),
                        error, sizeof(error)) == -1);
    CHECK(strstr(error, "itself") != NULL);

    CHECK(validate_file(CONFIG_PATH("cycle.yaml"),
                        error, sizeof(error)) == -1);
    CHECK(strstr(error, "Cycle") != NULL);

    CHECK(validate_file(CONFIG_PATH("disconnected.yaml"),
                        error, sizeof(error)) == -1);
    CHECK(strstr(error, "not connected") != NULL);

    /* Неверные аргументы. */
    CHECK(graph_validate(NULL, error, sizeof(error)) == -1);

    return TEST_RESULT();
}
