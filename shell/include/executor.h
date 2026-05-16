#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "shell.h"

int execute_shell_command(shell_cmd_t *cmd);
int execute_cmd_group(cmd_group_t *group, int is_background);
int execute_atomic(atomic_cmd_t *cmd, int input_fd, int output_fd);
int execute_builtin(atomic_cmd_t *cmd);
int execute_builtin_with_redirect(atomic_cmd_t *cmd);
int execute_pipeline(cmd_group_t *group, int is_background);
int is_builtin(const char *name);
void setup_redirections(atomic_cmd_t *cmd, int *input_fd, int *output_fd);
int execute_single_command(atomic_cmd_t *cmd, int is_background);

#endif