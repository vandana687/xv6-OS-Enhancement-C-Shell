#include "executor.h"
#include "builtins.h"
#include "background.h"
#include "redirection.h"
//############## LLM Generated Code Begins ##############
int execute_shell_command(shell_cmd_t *cmd) {
    if (cmd->sequential) {
        return execute_cmd_group(&cmd->groups[0], 
                               (cmd->is_background && 0 == cmd->group_count - 1));
    }
    
    for (int i = 0; i < cmd->group_count; i++) {
        int result = execute_cmd_group(&cmd->groups[i], 
                                     (cmd->is_background && i == cmd->group_count - 1));
        if (result != 0) return result;
    }
    return 0;
}
//############## LLM Generated Code Ends ##############
int execute_cmd_group(cmd_group_t *group, int is_background) {
    if (group->cmd_count == 1) {
        atomic_cmd_t *atomic = &group->commands[0];
        if (is_builtin(atomic->name)) {
            return execute_builtin_with_redirect(atomic);
        } else {
            return execute_single_command(atomic, is_background);
        }
    } else {
        return execute_pipeline(group, is_background);
    }
}

int execute_builtin_with_redirect(atomic_cmd_t *cmd) {
    int saved_stdout = -1, saved_stdin = -1;
    int result = 0;
    
    if (cmd->output_file || cmd->input_file) {
        if (cmd->output_file) {
            saved_stdout = dup(STDOUT_FILENO);
        }
        if (cmd->input_file) {
            saved_stdin = dup(STDIN_FILENO);
        }
        
        if (setup_command_redirections(cmd) != 0) {
            result = -1;
        } else {
            result = execute_builtin(cmd);
        }
        
        if (saved_stdout != -1) {
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        if (saved_stdin != -1) {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
    } else {
        result = execute_builtin(cmd);
    }
    
    return result;
}

int execute_pipeline(cmd_group_t *group, int is_background) {
    int pipe_count = group->cmd_count - 1;
    int pipes[pipe_count][2];
    pid_t pids[group->cmd_count];
    
    for (int i = 0; i < pipe_count; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            return -1;
        }
    }
    
    for (int i = 0; i < group->cmd_count; i++) {
        atomic_cmd_t *cmd = &group->commands[i];
        
        if (is_builtin(cmd->name) && group->cmd_count > 1) {
            pid_t pid = fork();
            if (pid == 0) {
                if (i > 0) {
                    dup2(pipes[i-1][0], STDIN_FILENO);
                }
                if (i < group->cmd_count - 1) {
                    dup2(pipes[i][1], STDOUT_FILENO);
                }
                for (int j = 0; j < pipe_count; j++) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
                int result = execute_builtin(cmd);
                exit(result);
            } else if (pid > 0) {
                pids[i] = pid;
            } else {
                perror("fork");
                return -1;
            }
        } else {
            pid_t pid = fork();
            if (pid == 0) {
                if (i > 0) {
                    dup2(pipes[i-1][0], STDIN_FILENO);
                }
                if (i < group->cmd_count - 1) {
                    dup2(pipes[i][1], STDOUT_FILENO);
                }
                for (int j = 0; j < pipe_count; j++) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
                if (setup_command_redirections(cmd) != 0) {
                    exit(1);
                }
                if (is_background && cmd->input_file == NULL && i == 0) {
                    int null_fd = open("/dev/null", O_RDONLY);
                    if (null_fd != -1) {
                        dup2(null_fd, STDIN_FILENO);
                        close(null_fd);
                    }
                }
                execvp(cmd->name, cmd->args);
                printf("Command not found!\n");
                exit(1);
            } else if (pid > 0) {
                pids[i] = pid;
            } else {
                perror("fork");
                return -1;
            }
        }
    }
    
    for (int i = 0; i < pipe_count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    if (is_background) {
        char command_str[MAX_INPUT_SIZE] = "";
        for (int i = 0; i < group->cmd_count; i++) {
            if (i > 0) strcat(command_str, " | ");
            strcat(command_str, group->commands[i].name);
        }
        add_background_job(pids[group->cmd_count - 1], command_str);
        printf("[%d] %d\n", get_job_count(), pids[group->cmd_count - 1]);
    } else {
        for (int i = 0; i < group->cmd_count; i++) {
            if (i == group->cmd_count - 1) {
                foreground_pid = pids[i];
            }
            int status;
            waitpid(pids[i], &status, 0);
        }
        foreground_pid = 0;
    }
    
    return 0;
}

int execute_single_command(atomic_cmd_t *cmd, int is_background) {
    pid_t pid = fork();
    
    if (pid == 0) {
        if (setup_command_redirections(cmd) != 0) {
            exit(1);
        }
        if (is_background && cmd->input_file == NULL) {
            int null_fd = open("/dev/null", O_RDONLY);
            if (null_fd != -1) {
                dup2(null_fd, STDIN_FILENO);
                close(null_fd);
            }
        }
        execvp(cmd->name, cmd->args);
        printf("Command not found!\n");
        exit(1);
    } else if (pid > 0) {
        if (is_background) {
            add_background_job(pid, cmd->name);
            printf("[%d] %d\n", get_job_count(), pid);
        } else {
            foreground_pid = pid;
            int status;
            waitpid(pid, &status, 0);
            foreground_pid = 0;
        }
        return 0;
    } else {
        perror("fork");
        return -1;
    }
}
