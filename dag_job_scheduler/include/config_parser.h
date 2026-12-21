#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include "job.h"
#include <stddef.h>

/*
 * Читает YAML-файл и заполняет graph.
 * Возвращает 0 при успехе, -1 при ошибке (текст в error_message).
 * При ошибке graph остаётся пустым и освобождать его не нужно.
 */
int config_load(const char *path,
                JobGraph *graph,
                char *error_message,
                size_t error_message_size);

#endif
