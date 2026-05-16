#ifndef PARSER_H
#define PARSER_H

#include "shell.h"

typedef struct {
    char **tokens;
    int count;
    int capacity;
} token_list_t;

// Parser functions
int parse_command(const char *input, shell_cmd_t *cmd);
int parse_atomic_command(const char *cmd_str, atomic_cmd_t *atomic);
int tokenize(const char *input, token_list_t *tokens);
int parse_shell_cmd(token_list_t *tokens, int *pos, shell_cmd_t *cmd);
int parse_cmd_group(token_list_t *tokens, int *pos, cmd_group_t *group);
int parse_atomic(token_list_t *tokens, int *pos, atomic_cmd_t *atomic);
void free_tokens(token_list_t *tokens);

#endif