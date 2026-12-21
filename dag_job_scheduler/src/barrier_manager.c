#include "barrier_manager.h"

#include <stdlib.h>
#include <string.h>

static Barrier *find_barrier(const BarrierManager *manager, const char *name)
{
    for (size_t i = 0; i < manager->barrier_count; i++) {
        if (strcmp(manager->barriers[i].name, name) == 0) {
            return &manager->barriers[i];
        }
    }

    return NULL;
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

int barrier_manager_init(BarrierManager *manager, const JobGraph *graph)
{
    if (manager == NULL || graph == NULL) {
        return -1;
    }

    manager->barriers = NULL;
    manager->barrier_count = 0;

    /* Барьеров не больше, чем задач. */
    manager->barriers = calloc(graph->job_count, sizeof(Barrier));
    if (manager->barriers == NULL) {
        return -1;
    }

    for (size_t i = 0; i < graph->job_count; i++) {
        const char *name = graph->jobs[i].barrier_name;

        if (name == NULL) {
            continue;
        }

        Barrier *barrier = find_barrier(manager, name);

        if (barrier == NULL) {
            barrier = &manager->barriers[manager->barrier_count];
            barrier->name = job_strdup(name);
            if (barrier->name == NULL) {
                barrier_manager_destroy(manager);
                return -1;
            }
            manager->barrier_count++;
        }

        barrier->total++;
    }

    return 0;
}

void barrier_manager_destroy(BarrierManager *manager)
{
    if (manager == NULL) {
        return;
    }

    for (size_t i = 0; i < manager->barrier_count; i++) {
        free(manager->barriers[i].name);
    }
    free(manager->barriers);

    manager->barriers = NULL;
    manager->barrier_count = 0;
}

void barrier_manager_mark_completed(BarrierManager *manager,
                                    const char *barrier_name)
{
    if (manager == NULL || barrier_name == NULL) {
        return;
    }

    Barrier *barrier = find_barrier(manager, barrier_name);

    if (barrier != NULL && barrier->completed < barrier->total) {
        barrier->completed++;
    }
}

bool barrier_manager_is_complete(const BarrierManager *manager,
                                 const char *barrier_name)
{
    if (manager == NULL || barrier_name == NULL) {
        return true;
    }

    const Barrier *barrier = find_barrier(manager, barrier_name);

    return barrier == NULL || barrier->completed == barrier->total;
}

bool barrier_manager_can_start(const BarrierManager *manager,
                               const JobGraph *graph,
                               const Job *job)
{
    for (size_t i = 0; i < job->dependency_count; i++) {
        const Job *dep = find_job(graph, job->depends_on[i]);

        if (dep == NULL || dep->barrier_name == NULL) {
            continue;
        }

        if (job->barrier_name != NULL &&
            strcmp(job->barrier_name, dep->barrier_name) == 0) {
            continue;
        }

        if (!barrier_manager_is_complete(manager, dep->barrier_name)) {
            return false;
        }
    }

    return true;
}
