#include "redirection.h"
#include "executor.h"

int setup_command_redirections(atomic_cmd_t *cmd) {
   
    if (cmd->input_file != NULL) {
        int input_fd = open(cmd->input_file, O_RDONLY);
        if (input_fd < 0) {
            printf("No such file or directory\n");
            return -1;
        }
        if (dup2(input_fd, STDIN_FILENO) < 0) {
            perror("dup2 input");
            close(input_fd);
            return -1;
        }
        close(input_fd);
    }
    
   
    if (cmd->output_file != NULL) {
        int output_fd;
        if (cmd->append_output) {
            output_fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        } else {
            output_fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }
        
        if (output_fd < 0) {
            printf("Unable to create file for writing\n");
            return -1;
        }
        
        if (dup2(output_fd, STDOUT_FILENO) < 0) {
            perror("dup2 output");
            close(output_fd);
            return -1;
        }
        close(output_fd);
    }
    
    return 0;
}

int create_pipe_chain(cmd_group_t *group, int *pids, int is_background) {
    (void)pids; 
    return execute_pipeline(group, is_background);
}

void close_pipe_fds(int pipes[][2], int pipe_count) {
    for (int i = 0; i < pipe_count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}