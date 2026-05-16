#include "parser.h"
#include "utils.h"

int parse_command(const char *input, shell_cmd_t *cmd) {
    memset(cmd, 0, sizeof(shell_cmd_t));
    
    char *input_copy = strdup(input);
    char *trimmed = trim_whitespace(input_copy);
    
    if (strlen(trimmed) == 0) {
        free(input_copy);
        return -1;
    }
    
    int len = strlen(trimmed);
    if (len > 0 && trimmed[len-1] == '&') {
        cmd->is_background = 1;
        trimmed[len-1] = '\0';
        trimmed = trim_whitespace(trimmed);
    }
    
    char *semicolon = strchr(trimmed, ';');
    if (semicolon) {
        cmd->sequential = 1;
        *semicolon = '\0';
        trimmed = trim_whitespace(trimmed);
    }
    
    cmd->groups = malloc(sizeof(cmd_group_t));
    cmd->group_count = 1;
    cmd->groups[0].commands = NULL;
    cmd->groups[0].cmd_count = 0;
    
    char *pipe_rest = trimmed;
    int cmd_in_group = 0;
    
    char *pipe_token;
    char *pipe_pos;
    
    //############## LLM Generated Code Begins ##############
    while ((pipe_pos = strchr(pipe_rest, '|')) != NULL) {
        *pipe_pos = '\0';
        pipe_token = trim_whitespace(pipe_rest);
        
        if (strlen(pipe_token) > 0) {
            cmd->groups[0].commands = realloc(cmd->groups[0].commands, 
                                             (cmd_in_group + 1) * sizeof(atomic_cmd_t));
            
            atomic_cmd_t *atomic = &cmd->groups[0].commands[cmd_in_group];
            memset(atomic, 0, sizeof(atomic_cmd_t));
            
            parse_atomic_command(pipe_token, atomic);
            cmd_in_group++;
        }
        
        pipe_rest = pipe_pos + 1;
    }
    //############## LLM Generated Code Ends ##############
    pipe_token = trim_whitespace(pipe_rest);
    if (strlen(pipe_token) > 0) {
        cmd->groups[0].commands = realloc(cmd->groups[0].commands, 
                                         (cmd_in_group + 1) * sizeof(atomic_cmd_t));
        
        atomic_cmd_t *atomic = &cmd->groups[0].commands[cmd_in_group];
        memset(atomic, 0, sizeof(atomic_cmd_t));
        
        parse_atomic_command(pipe_token, atomic);
        cmd_in_group++;
    }
    
    cmd->groups[0].cmd_count = cmd_in_group;
    free(input_copy);
    return 0;
}

int parse_atomic_command(const char *cmd_str, atomic_cmd_t *atomic) {
    char *cmd_copy = strdup(cmd_str);
    atomic->args = malloc(MAX_ARGS * sizeof(char*));
    atomic->arg_count = 0;
    
    char *redirect_files[10];
    char redirect_types[10];
    int redirect_count = 0;
    
    char *token = strtok(cmd_copy, " \t");
    char *prev_token = NULL;
    
    while (token != NULL) {
        if (prev_token != NULL && 
            (strcmp(prev_token, ">") == 0 || strcmp(prev_token, ">>") == 0 || strcmp(prev_token, "<") == 0)) {
            if (redirect_count < 10) {
                redirect_files[redirect_count] = strdup(token);
                if (strcmp(prev_token, ">") == 0) {
                    redirect_types[redirect_count] = 'o';
                } else if (strcmp(prev_token, ">>") == 0) {
                    redirect_types[redirect_count] = 'a';
                } else if (strcmp(prev_token, "<") == 0) {
                    redirect_types[redirect_count] = 'i';
                }
                redirect_count++;
            }
            prev_token = NULL;
        } else if (strcmp(token, ">") == 0 || strcmp(token, ">>") == 0 || strcmp(token, "<") == 0) {
            prev_token = token;
        } else {
            prev_token = NULL;
        }
        token = strtok(NULL, " \t");
    }
    
    for (int i = 0; i < redirect_count; i++) {
        if (redirect_types[i] == 'i') {
            int test_fd = open(redirect_files[i], O_RDONLY);
            if (test_fd < 0) {
                if (atomic->input_file) free(atomic->input_file);
                atomic->input_file = strdup(redirect_files[i]);
                break;
            }
            close(test_fd);
            if (atomic->input_file) free(atomic->input_file);
            atomic->input_file = strdup(redirect_files[i]);
        } else {
            int flags = (redirect_types[i] == 'a') ? (O_WRONLY | O_CREAT | O_APPEND) : (O_WRONLY | O_CREAT | O_TRUNC);
            int test_fd = open(redirect_files[i], flags, 0644);
            if (test_fd < 0) {
                if (atomic->output_file) free(atomic->output_file);
                atomic->output_file = strdup(redirect_files[i]);
                atomic->append_output = (redirect_types[i] == 'a');
                break;
            }
            close(test_fd);
            if (atomic->output_file) free(atomic->output_file);
            atomic->output_file = strdup(redirect_files[i]);
            atomic->append_output = (redirect_types[i] == 'a');
        }
    }
    
    for (int i = 0; i < redirect_count; i++) {
        free(redirect_files[i]);
    }
    
    free(cmd_copy);
    cmd_copy = strdup(cmd_str);
    token = strtok(cmd_copy, " \t");
    int skip_next = 0;
    
    while (token != NULL && atomic->arg_count < MAX_ARGS - 1) {
        if (skip_next) {
            skip_next = 0;
            token = strtok(NULL, " \t");
            continue;
        }
        
        if (strcmp(token, ">") == 0 || strcmp(token, ">>") == 0 || strcmp(token, "<") == 0) {
            skip_next = 1;
            token = strtok(NULL, " \t");
            continue;
        }
        
        atomic->args[atomic->arg_count] = strdup(token);
        if (atomic->arg_count == 0) {
            atomic->name = strdup(token);
        }
        atomic->arg_count++;
        token = strtok(NULL, " \t");
    }
    
    atomic->args[atomic->arg_count] = NULL;
    free(cmd_copy);
    return 0;
}
