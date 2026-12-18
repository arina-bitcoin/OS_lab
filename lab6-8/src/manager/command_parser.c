#include "command_parser.h"

#include <stdio.h>
#include <string.h>

int command_parse(const char *line, Command *cmd) {
    if (cmd == NULL) {
        return -1;
    }

    cmd->type = CMD_UNKNOWN;
    cmd->id = -1;
    cmd->parent_id = -1;
    cmd->interval = -1;
    cmd->message[0] = '\0';

    if (sscanf(line, "create %d %d", &cmd->id, &cmd->parent_id) == 2) {
        cmd->type = CMD_CREATE;
        return 0;
    }

    if (sscanf(line, "create %d", &cmd->id) == 1) {
        cmd->type = CMD_CREATE;
        return 0;
    }

    if (sscanf(line, "exec %d %255[^\n]", &cmd->id, cmd->message) == 2) {
        cmd->type = CMD_EXEC;
        return 0;
    }

    if (sscanf(line, "remove %d", &cmd->id) == 1) {
        cmd->type = CMD_REMOVE;
        return 0;
    }

    if (sscanf(line, "heartbit %d", &cmd->interval) == 1) {
        cmd->type = CMD_HEARTBIT;
        return 0;
    }

    if (strncmp(line, "exit", 4) == 0) {
        cmd->type = CMD_EXIT;
        return 0;
    }

    return -1;
}
