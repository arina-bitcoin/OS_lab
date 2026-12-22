#ifndef BARRIER_MANAGER_H
#define BARRIER_MANAGER_H

#include "job.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *name;
    size_t total;      /* сколько задач входит в барьер */
    size_t completed;  /* сколько из них уже завершено успешно */
} Barrier;

typedef struct {
    Barrier *barriers;
    size_t barrier_count;
} BarrierManager;

/*
 * Собирает барьеры по полю barrier_name задач графа.
 * Возвращает 0 при успехе, -1 при нехватке памяти.
 */
int barrier_manager_init(BarrierManager *manager, const JobGraph *graph);

void barrier_manager_destroy(BarrierManager *manager);

/* Отмечает, что задача барьера завершилась. Для имени NULL ничего не делает. */
void barrier_manager_mark_completed(BarrierManager *manager,
                                    const char *barrier_name);

/*
 * true, если барьера нет, имя NULL или все его задачи завершены.
 */
bool barrier_manager_is_complete(const BarrierManager *manager,
                                 const char *barrier_name);

/*
 * Может ли задача job стартовать с точки зрения барьеров:
 * для каждой зависимости, входящей в чужой барьер, барьер должен
 * быть полностью завершён. Зависимость внутри собственного барьера
 * задачи ожидания барьера не требует.
 *
 * Модуль не потокобезопасен: вызывающий (Scheduler) держит свой mutex.
 */
bool barrier_manager_can_start(const BarrierManager *manager,
                               const JobGraph *graph,
                               const Job *job);

#endif
