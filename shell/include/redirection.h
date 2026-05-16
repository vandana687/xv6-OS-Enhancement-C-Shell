#ifndef REDIRECTION_H
#define REDIRECTION_H

#include "shell.h"

int setup_command_redirections(atomic_cmd_t *cmd);
int execute_pipeline(cmd_group_t *group, int is_background);
int create_pipe_chain(cmd_group_t *group, int *pids, int is_background);
void close_pipe_fds(int pipes[][2], int pipe_count);

#endif
