#include "config_parser.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIELD_ID 0x01u
#define FIELD_TYPE 0x02u
#define FIELD_DURATION 0x04u
#define FIELD_MESSAGE 0x08u
#define FIELD_DEPENDS 0x10u
#define FIELD_BARRIER 0x20u

typedef enum {
    SECTION_ROOT,
    SECTION_JOBS,
    SECTION_DEPENDS
} Section;

static void set_error(char *buf, size_t size, const char *fmt, ...)
{
    if (buf == NULL || size == 0) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, size, fmt, args);
    va_end(args);
}

static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }

    size_t len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1])) {
        text[--len] = '\0';
    }

    return text;
}

static void strip_comment(char *text)
{
    char quote = '\0';

    for (size_t i = 0; text[i] != '\0'; i++) {
        char ch = text[i];

        if (quote == '"' && ch == '\\' && text[i + 1] != '\0') {
            i++;
            continue;
        }
        if (quote != '\0') {
            if (ch == quote) {
                quote = '\0';
            }
            continue;
        }
        if (ch == '"' || ch == '\'') {
            quote = ch;
        } else if (ch == '#') {
            text[i] = '\0';
            return;
        }
    }
}

static int split_mapping(char *text, char **key, char **value)
{
    char *colon = strchr(text, ':');
    if (colon == NULL) {
        return -1;
    }

    *colon = '\0';
    *key = trim(text);
    *value = trim(colon + 1);
    return **key == '\0' ? -1 : 0;
}

static int parse_scalar(char *text, char **out)
{
    char *value = trim(text);
    size_t len = strlen(value);

    *out = NULL;
    if (len == 0) {
        return -1;
    }

    if (value[0] != '"' && value[0] != '\'') {
        if (value[len - 1] == '"' || value[len - 1] == '\'' ||
            value[0] == '[' || value[0] == ']') {
            return -1;
        }
        *out = job_strdup(value);
        return *out == NULL ? -1 : 0;
    }

    char quote = value[0];
    if (len < 2 || value[len - 1] != quote) {
        return -1;
    }

    char *result = malloc(len);
    if (result == NULL) {
        return -1;
    }

    size_t output = 0;
    for (size_t i = 1; i < len - 1; i++) {
        char ch = value[i];

        if (quote == '"' && ch == '\\') {
            if (++i >= len - 1) {
                free(result);
                return -1;
            }
            ch = value[i];
            switch (ch) {
            case '"': result[output++] = '"'; break;
            case '\\': result[output++] = '\\'; break;
            case '/': result[output++] = '/'; break;
            case 'b': result[output++] = '\b'; break;
            case 'f': result[output++] = '\f'; break;
            case 'n': result[output++] = '\n'; break;
            case 'r': result[output++] = '\r'; break;
            case 't': result[output++] = '\t'; break;
            default:
                free(result);
                return -1;
            }
        } else if (ch == quote) {
            if (quote != '\'' || i + 1 >= len - 1 || value[i + 1] != '\'') {
                free(result);
                return -1;
            }
            result[output++] = '\'';
            i++;
        } else {
            result[output++] = ch;
        }
    }

    result[output] = '\0';
    *out = result;
    return 0;
}

static int parse_uint(const char *text, unsigned int *out)
{
    if (text == NULL || *text == '\0' || *text == '-') {
        return -1;
    }

    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);

    if (errno != 0 || end == text || *end != '\0' || value > UINT_MAX) {
        return -1;
    }

    *out = (unsigned int)value;
    return 0;
}

static int add_dependency(Job *job, char *dependency)
{
    char **dependencies = realloc(
        job->depends_on, (job->dependency_count + 1) * sizeof(char *));
    if (dependencies == NULL) {
        return -1;
    }

    job->depends_on = dependencies;
    job->depends_on[job->dependency_count++] = dependency;
    return 0;
}

static int parse_inline_dependencies(Job *job, char *value)
{
    value = trim(value);
    size_t len = strlen(value);

    if (len < 2 || value[0] != '[' || value[len - 1] != ']') {
        return -1;
    }

    value[len - 1] = '\0';
    char *item = value + 1;
    if (*trim(item) == '\0') {
        return 0;
    }

    char quote = '\0';
    for (char *p = item;; p++) {
        char ch = *p;

        if (quote == '"' && ch == '\\' && p[1] != '\0') {
            p++;
            continue;
        }
        if (quote != '\0') {
            if (ch == quote) {
                quote = '\0';
            }
            continue;
        }
        if (ch == '"' || ch == '\'') {
            quote = ch;
            continue;
        }
        if (ch != ',' && ch != '\0') {
            continue;
        }

        *p = '\0';
        char *dependency = NULL;
        if (parse_scalar(item, &dependency) != 0 || dependency[0] == '\0' ||
            add_dependency(job, dependency) != 0) {
            free(dependency);
            return -1;
        }
        if (ch == '\0') {
            return 0;
        }
        item = p + 1;
    }
}

static int validate_job(const Job *job, unsigned int fields,
                        size_t line, char *err, size_t err_size)
{
    if ((fields & FIELD_ID) == 0 || job->id == NULL || job->id[0] == '\0') {
        set_error(err, err_size, "Line %zu: job without a valid 'id'", line);
        return -1;
    }
    if ((fields & FIELD_TYPE) == 0) {
        set_error(err, err_size, "Line %zu: job '%s' is missing 'type'",
                  line, job->id);
        return -1;
    }
    if (job->type == JOB_TYPE_SLEEP && (fields & FIELD_DURATION) == 0) {
        set_error(err, err_size,
                  "Line %zu: sleep job '%s' requires 'duration'",
                  line, job->id);
        return -1;
    }
    if (job->type == JOB_TYPE_WRITE && (fields & FIELD_MESSAGE) == 0) {
        set_error(err, err_size,
                  "Line %zu: write job '%s' requires 'message'",
                  line, job->id);
        return -1;
    }
    return 0;
}

static int append_job(JobGraph *graph, Job **job, unsigned int *fields)
{
    Job *jobs = realloc(graph->jobs,
                        (graph->job_count + 1) * sizeof(Job));
    if (jobs == NULL) {
        return -1;
    }

    graph->jobs = jobs;
    *job = &graph->jobs[graph->job_count++];
    memset(*job, 0, sizeof(**job));
    (*job)->status = JOB_PENDING;
    *fields = 0;
    return 0;
}

static int parse_job_field(Job *job, char *key, char *value,
                           unsigned int *fields, Section *section,
                           size_t indent, size_t *depends_indent,
                           size_t line, char *err, size_t err_size)
{
    unsigned int field;
    if (strcmp(key, "id") == 0) {
        field = FIELD_ID;
    } else if (strcmp(key, "type") == 0) {
        field = FIELD_TYPE;
    } else if (strcmp(key, "duration") == 0) {
        field = FIELD_DURATION;
    } else if (strcmp(key, "message") == 0) {
        field = FIELD_MESSAGE;
    } else if (strcmp(key, "depends_on") == 0) {
        field = FIELD_DEPENDS;
    } else if (strcmp(key, "barrier") == 0) {
        field = FIELD_BARRIER;
    } else {
        set_error(err, err_size, "Line %zu: unknown job field '%s'", line, key);
        return -1;
    }

    if ((*fields & field) != 0) {
        set_error(err, err_size, "Line %zu: duplicate job field '%s'", line, key);
        return -1;
    }
    *fields |= field;
    *section = SECTION_JOBS;

    if (field == FIELD_DEPENDS) {
        if (*value == '\0') {
            *section = SECTION_DEPENDS;
            *depends_indent = indent;
            return 0;
        }
        if (parse_inline_dependencies(job, value) != 0) {
            set_error(err, err_size,
                      "Line %zu: 'depends_on' must be a list of strings", line);
            return -1;
        }
        return 0;
    }

    char *scalar = NULL;
    if (parse_scalar(value, &scalar) != 0) {
        set_error(err, err_size, "Line %zu: invalid value for '%s'", line, key);
        return -1;
    }

    int rc = 0;
    switch (field) {
    case FIELD_ID:
        if (scalar[0] == '\0') {
            rc = -1;
        } else {
            job->id = scalar;
            scalar = NULL;
        }
        break;
    case FIELD_TYPE:
        if (strcmp(scalar, "sleep") == 0) {
            job->type = JOB_TYPE_SLEEP;
        } else if (strcmp(scalar, "write") == 0) {
            job->type = JOB_TYPE_WRITE;
        } else if (strcmp(scalar, "fail") == 0) {
            job->type = JOB_TYPE_FAIL;
        } else {
            rc = -1;
        }
        break;
    case FIELD_DURATION:
        rc = parse_uint(scalar, &job->duration_ms);
        break;
    case FIELD_MESSAGE:
        job->message = scalar;
        scalar = NULL;
        break;
    case FIELD_BARRIER:
        if (scalar[0] == '\0') {
            rc = -1;
        } else {
            job->barrier_name = scalar;
            scalar = NULL;
        }
        break;
    default:
        rc = -1;
        break;
    }

    free(scalar);
    if (rc != 0) {
        set_error(err, err_size, "Line %zu: invalid value for '%s'", line, key);
    }
    return rc;
}

int config_load(const char *path,
                JobGraph *graph,
                char *error_message,
                size_t error_message_size)
{
    if (error_message != NULL && error_message_size > 0) {
        error_message[0] = '\0';
    }
    if (path == NULL || graph == NULL) {
        set_error(error_message, error_message_size, "Invalid config arguments");
        return -1;
    }

    memset(graph, 0, sizeof(*graph));

    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        set_error(error_message, error_message_size,
                  "Cannot open config file '%s'", path);
        return -1;
    }

    char *line = NULL;
    size_t capacity = 0;
    size_t line_number = 0;
    size_t job_indent = 0;
    size_t depends_indent = 0;
    ssize_t length;
    bool has_max_parallel = false;
    bool has_jobs = false;
    Section section = SECTION_ROOT;
    Job *current_job = NULL;
    unsigned int fields = 0;

    while ((length = getline(&line, &capacity, file)) >= 0) {
        (void)length;
        line_number++;

        char *text = line;
        size_t indent = 0;
        while (*text == ' ') {
            indent++;
            text++;
        }
        if (*text == '\t') {
            set_error(error_message, error_message_size,
                      "Line %zu: tabs are not allowed in indentation",
                      line_number);
            goto fail;
        }

        strip_comment(text);
        char *content = trim(text);
        if (*content == '\0') {
            continue;
        }

        char *key = NULL;
        char *value = NULL;

        if (indent == 0) {
            if (current_job != NULL &&
                validate_job(current_job, fields, line_number,
                             error_message, error_message_size) != 0) {
                goto fail;
            }
            current_job = NULL;
            section = SECTION_ROOT;

            if (split_mapping(content, &key, &value) != 0) {
                set_error(error_message, error_message_size,
                          "Line %zu: expected 'key: value'", line_number);
                goto fail;
            }

            if (strcmp(key, "max_parallel_jobs") == 0) {
                if (has_max_parallel) {
                    set_error(error_message, error_message_size,
                              "Line %zu: duplicate 'max_parallel_jobs'",
                              line_number);
                    goto fail;
                }
                char *scalar = NULL;
                if (parse_scalar(value, &scalar) != 0 ||
                    parse_uint(scalar, &graph->max_parallel_jobs) != 0 ||
                    graph->max_parallel_jobs == 0) {
                    free(scalar);
                    set_error(error_message, error_message_size,
                              "Line %zu: 'max_parallel_jobs' must be a positive integer",
                              line_number);
                    goto fail;
                }
                free(scalar);
                has_max_parallel = true;
            } else if (strcmp(key, "jobs") == 0) {
                if (has_jobs || *value != '\0') {
                    set_error(error_message, error_message_size,
                              "Line %zu: invalid or duplicate 'jobs' list",
                              line_number);
                    goto fail;
                }
                has_jobs = true;
                section = SECTION_JOBS;
            } else {
                set_error(error_message, error_message_size,
                          "Line %zu: unknown top-level field '%s'",
                          line_number, key);
                goto fail;
            }
            continue;
        }

        if (!has_jobs) {
            set_error(error_message, error_message_size,
                      "Line %zu: job field outside the 'jobs' list",
                      line_number);
            goto fail;
        }

        if (content[0] == '-') {
            if (!isspace((unsigned char)content[1])) {
                set_error(error_message, error_message_size,
                          "Line %zu: expected a space after '-'", line_number);
                goto fail;
            }

            if (section == SECTION_DEPENDS && indent > depends_indent) {
                char *dependency = NULL;
                if (parse_scalar(content + 1, &dependency) != 0 ||
                    dependency[0] == '\0' ||
                    add_dependency(current_job, dependency) != 0) {
                    free(dependency);
                    set_error(error_message, error_message_size,
                              "Line %zu: invalid dependency", line_number);
                    goto fail;
                }
                continue;
            }

            if (current_job != NULL &&
                validate_job(current_job, fields, line_number,
                             error_message, error_message_size) != 0) {
                goto fail;
            }
            if (append_job(graph, &current_job, &fields) != 0) {
                set_error(error_message, error_message_size,
                          "Line %zu: out of memory", line_number);
                goto fail;
            }
            job_indent = indent;
            section = SECTION_JOBS;
            content = trim(content + 1);
        } else {
            if (current_job == NULL || indent <= job_indent) {
                set_error(error_message, error_message_size,
                          "Line %zu: invalid job indentation", line_number);
                goto fail;
            }
        }

        if (split_mapping(content, &key, &value) != 0 ||
            parse_job_field(current_job, key, value, &fields, &section,
                            indent, &depends_indent, line_number,
                            error_message, error_message_size) != 0) {
            if (error_message != NULL && error_message_size > 0 &&
                error_message[0] == '\0') {
                set_error(error_message, error_message_size,
                          "Line %zu: expected 'key: value'", line_number);
            }
            goto fail;
        }
    }

    if (ferror(file)) {
        set_error(error_message, error_message_size,
                  "Cannot read config file '%s'", path);
        goto fail;
    }
    if (current_job != NULL &&
        validate_job(current_job, fields, line_number,
                     error_message, error_message_size) != 0) {
        goto fail;
    }
    if (!has_max_parallel) {
        set_error(error_message, error_message_size,
                  "Missing 'max_parallel_jobs'");
        goto fail;
    }
    if (!has_jobs || graph->job_count == 0) {
        set_error(error_message, error_message_size,
                  "Missing or empty 'jobs' list");
        goto fail;
    }

    free(line);
    fclose(file);
    return 0;

fail:
    free(line);
    fclose(file);
    job_graph_free(graph);
    return -1;
}
