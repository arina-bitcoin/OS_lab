#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

typedef enum {
    CMD_UNKNOWN,
    CMD_CREATE,
    CMD_EXEC,
    CMD_REMOVE,
    CMD_HEARTBIT,
    CMD_EXIT
} CommandType;

typedef struct {
    CommandType type;
    int id;
    int parent_id;
    int interval;
    char message[256];
} Command;

int command_parse(const char *line, Command *cmd);

#endif
