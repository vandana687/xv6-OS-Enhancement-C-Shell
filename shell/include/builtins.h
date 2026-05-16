#ifndef BUILTINS_H
#define BUILTINS_H

#include "shell.h"

int is_builtin(const char *name);
int execute_builtin(atomic_cmd_t *cmd);
int builtin_hop(char **args);
int builtin_reveal(char **args);
int builtin_log(char **args);
int builtin_activities(char **args);
int builtin_ping(char **args);
int builtin_fg(char **args);
int builtin_bg(char **args);
int builtin_echo(char **args);

void load_history(void);
void save_history(void);
void add_to_history(const char *command);
char* get_history_command(int index);

#endif