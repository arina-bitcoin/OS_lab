#include "config_parser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>

static void set_error(char *buf, size_t size, const char *fmt, const char *arg)
{
    if (buf != NULL && size > 0) {
        snprintf(buf, size, fmt, arg != NULL ? arg : "");
    }
}

static const char *scalar_value(yaml_node_t *node)
{
    if (node == NULL || node->type != YAML_SCALAR_NODE) {
        return NULL;
    }
    return (const char *)node->data.scalar.value;
}

static int parse_uint(const char *text, unsigned int *out)
{
    if (text == NULL || *text == '\0' || *text == '-') {
        return -1;
    }
    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);

    if (errno != 0 || *end != '\0' || value > 0xFFFFFFFFUL) {
        return -1;
    }

    *out = (unsigned int)value;
    return 0;
}

static int parse_depends_on(yaml_document_t *doc, yaml_node_t *seq, Job *job,
                            char *err, size_t err_size)
{
    if (seq->type != YAML_SEQUENCE_NODE) {
        set_error(err, err_size,
                  "Job '%s': depends_on must be a list", job->id);
        return -1;
    }

    size_t count = (size_t)(seq->data.sequence.items.top -
                            seq->data.sequence.items.start);
    if (count == 0) {
        return 0;
    }

    job->depends_on = calloc(count, sizeof(char *));
    if (job->depends_on == NULL) {
        set_error(err, err_size, "Out of memory%s", "");
        return -1;
    }

    for (yaml_node_item_t *it = seq->data.sequence.items.start;
         it < seq->data.sequence.items.top; it++) {
        const char *dep = scalar_value(yaml_document_get_node(doc, *it));

        if (dep == NULL) {
            set_error(err, err_size,
                      "Job '%s': depends_on items must be strings", job->id);
            return -1;
        }

        job->depends_on[job->dependency_count] = job_strdup(dep);
        if (job->depends_on[job->dependency_count] == NULL) {
            set_error(err, err_size, "Out of memory%s", "");
            return -1;
        }
        job->dependency_count++;
    }

    return 0;
}

static int parse_job(yaml_document_t *doc, yaml_node_t *node, Job *job,
                     char *err, size_t err_size)
{
    if (node->type != YAML_MAPPING_NODE) {
        set_error(err, err_size, "Each job must be a mapping%s", "");
        return -1;
    }

    int has_type = 0;
    int has_duration = 0;
    int has_message = 0;

    job->status = JOB_PENDING;

    for (yaml_node_pair_t *p = node->data.mapping.pairs.start;
         p < node->data.mapping.pairs.top; p++) {
        const char *key = scalar_value(yaml_document_get_node(doc, p->key));
        const char *val = scalar_value(yaml_document_get_node(doc, p->value));

        if (key != NULL && strcmp(key, "id") == 0 && val != NULL) {
            job->id = job_strdup(val);
            if (job->id == NULL) {
                set_error(err, err_size, "Out of memory%s", "");
                return -1;
            }
        }
    }

    if (job->id == NULL || job->id[0] == '\0') {
        set_error(err, err_size, "Job without a valid 'id'%s", "");
        return -1;
    }

    for (yaml_node_pair_t *p = node->data.mapping.pairs.start;
         p < node->data.mapping.pairs.top; p++) {
        const char *key = scalar_value(yaml_document_get_node(doc, p->key));
        yaml_node_t *value_node = yaml_document_get_node(doc, p->value);
        const char *val = scalar_value(value_node);

        if (key == NULL) {
            set_error(err, err_size, "Job '%s': invalid key", job->id);
            return -1;
        }

        if (strcmp(key, "id") == 0) {
            continue;
        } else if (strcmp(key, "type") == 0) {
            if (val == NULL) {
                set_error(err, err_size, "Job '%s': invalid type", job->id);
                return -1;
            }
            if (strcmp(val, "sleep") == 0) {
                job->type = JOB_TYPE_SLEEP;
            } else if (strcmp(val, "write") == 0) {
                job->type = JOB_TYPE_WRITE;
            } else if (strcmp(val, "fail") == 0) {
                job->type = JOB_TYPE_FAIL;
            } else {
                set_error(err, err_size,
                          "Job '%s': unknown type", job->id);
                return -1;
            }
            has_type = 1;
        } else if (strcmp(key, "duration") == 0) {
            if (parse_uint(val, &job->duration_ms) != 0) {
                set_error(err, err_size,
                          "Job '%s': invalid duration", job->id);
                return -1;
            }
            has_duration = 1;
        } else if (strcmp(key, "message") == 0) {
            if (val == NULL) {
                set_error(err, err_size,
                          "Job '%s': invalid message", job->id);
                return -1;
            }
            job->message = job_strdup(val);
            if (job->message == NULL) {
                set_error(err, err_size, "Out of memory%s", "");
                return -1;
            }
            has_message = 1;
        } else if (strcmp(key, "barrier") == 0) {
            if (val == NULL || val[0] == '\0') {
                set_error(err, err_size,
                          "Job '%s': invalid barrier", job->id);
                return -1;
            }
            job->barrier_name = job_strdup(val);
            if (job->barrier_name == NULL) {
                set_error(err, err_size, "Out of memory%s", "");
                return -1;
            }
        } else if (strcmp(key, "depends_on") == 0) {
            if (parse_depends_on(doc, value_node, job, err, err_size) != 0) {
                return -1;
            }
        } else {
            set_error(err, err_size, "Job '%s': unknown field", job->id);
            return -1;
        }
    }

    if (!has_type) {
        set_error(err, err_size, "Job '%s': missing 'type'", job->id);
        return -1;
    }
    if (job->type == JOB_TYPE_SLEEP && !has_duration) {
        set_error(err, err_size,
                  "Job '%s': sleep job requires 'duration'", job->id);
        return -1;
    }
    if (job->type == JOB_TYPE_WRITE && !has_message) {
        set_error(err, err_size,
                  "Job '%s': write job requires 'message'", job->id);
        return -1;
    }

    return 0;
}

static int build_graph(yaml_document_t *doc, JobGraph *graph,
                       char *err, size_t err_size)
{
    yaml_node_t *root = yaml_document_get_root_node(doc);

    if (root == NULL || root->type != YAML_MAPPING_NODE) {
        set_error(err, err_size, "Config root must be a mapping%s", "");
        return -1;
    }

    yaml_node_t *jobs_node = NULL;
    int has_max_parallel = 0;

    for (yaml_node_pair_t *p = root->data.mapping.pairs.start;
         p < root->data.mapping.pairs.top; p++) {
        const char *key = scalar_value(yaml_document_get_node(doc, p->key));
        yaml_node_t *value_node = yaml_document_get_node(doc, p->value);

        if (key == NULL) {
            set_error(err, err_size, "Invalid top-level key%s", "");
            return -1;
        }

        if (strcmp(key, "max_parallel_jobs") == 0) {
            if (parse_uint(scalar_value(value_node),
                           &graph->max_parallel_jobs) != 0 ||
                graph->max_parallel_jobs == 0) {
                set_error(err, err_size,
                          "max_parallel_jobs must be a positive integer%s",
                          "");
                return -1;
            }
            has_max_parallel = 1;
        } else if (strcmp(key, "jobs") == 0) {
            jobs_node = value_node;
        } else {
            set_error(err, err_size, "Unknown top-level field '%s'", key);
            return -1;
        }
    }

    if (!has_max_parallel) {
        set_error(err, err_size, "Missing 'max_parallel_jobs'%s", "");
        return -1;
    }
    if (jobs_node == NULL || jobs_node->type != YAML_SEQUENCE_NODE) {
        set_error(err, err_size, "Missing or invalid 'jobs' list%s", "");
        return -1;
    }

    size_t count = (size_t)(jobs_node->data.sequence.items.top -
                            jobs_node->data.sequence.items.start);
    if (count == 0) {
        set_error(err, err_size, "'jobs' list is empty%s", "");
        return -1;
    }

    graph->jobs = calloc(count, sizeof(Job));
    if (graph->jobs == NULL) {
        set_error(err, err_size, "Out of memory%s", "");
        return -1;
    }

    for (yaml_node_item_t *it = jobs_node->data.sequence.items.start;
         it < jobs_node->data.sequence.items.top; it++) {
        yaml_node_t *job_node = yaml_document_get_node(doc, *it);
        Job *job = &graph->jobs[graph->job_count];

        graph->job_count++;

        if (parse_job(doc, job_node, job, err, err_size) != 0) {
            return -1;
        }
    }

    return 0;
}

int config_load(const char *path,
                JobGraph *graph,
                char *error_message,
                size_t error_message_size)
{
    if (path == NULL || graph == NULL) {
        return -1;
    }

    memset(graph, 0, sizeof(*graph));

    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        set_error(error_message, error_message_size,
                  "Cannot open config file '%s'", path);
        return -1;
    }

    yaml_parser_t parser;
    yaml_document_t doc;

    if (!yaml_parser_initialize(&parser)) {
        fclose(file);
        set_error(error_message, error_message_size,
                  "Cannot initialize YAML parser%s", "");
        return -1;
    }

    yaml_parser_set_input_file(&parser, file);

    if (!yaml_parser_load(&parser, &doc)) {
        set_error(error_message, error_message_size,
                  "YAML syntax error: %s",
                  parser.problem != NULL ? parser.problem : "unknown");
        yaml_parser_delete(&parser);
        fclose(file);
        return -1;
    }

    int rc = build_graph(&doc, graph, error_message, error_message_size);

    yaml_document_delete(&doc);
    yaml_parser_delete(&parser);
    fclose(file);

    if (rc != 0) {
        job_graph_free(graph);
        return -1;
    }

    return 0;
}
