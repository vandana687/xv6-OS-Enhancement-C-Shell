#define _GNU_SOURCE
#include "shell.h"
#include "parser.h"
#include "executor.h"
#include "signals.h"
#include "background.h"
#include "utils.h"
#include "builtins.h"

char home_dir[MAX_PATH];
char prev_dir[MAX_PATH];
char current_dir[MAX_PATH];
pid_t shell_pid;
pid_t foreground_pid = 0;

int execute_sequential_commands(const char *input);
int handle_log_execute(const char *input);

int main() {
    char input[MAX_INPUT_SIZE];
    shell_cmd_t cmd;
    
    if (init_shell() != 0) {
        fprintf(stderr, "Failed to initialize shell\n");
        return 1;
    }
    
    while (1) {
        check_background_jobs();
        display_prompt();
        
        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("logout\n");
            kill_all_jobs();
            exit(0);
        }
        
        input[strcspn(input, "\n")] = 0;
        
        if (strlen(trim_whitespace(input)) == 0) {
            continue;
        }
        
        if (strchr(input, ';')) {
            execute_sequential_commands(input);
            continue;
        }
        
        if (handle_log_execute(input)) {
            continue;
        }
        
        if (strstr(input, "log") != input) {
            add_to_history(input);
        }
        
        if (parse_command(input, &cmd) != 0) {
            printf("Invalid Syntax!\n");
            continue;
        }
        
        execute_shell_command(&cmd);
        cleanup_command(&cmd);
    }
    
    return 0;
}

int execute_sequential_commands(const char *input) {
    char *input_copy = strdup(input);
    char *command;
    char *rest = input_copy;
    shell_cmd_t cmd;
    
    char *semicolon;
    while ((semicolon = strchr(rest, ';')) != NULL) {
        *semicolon = '\0';
        command = trim_whitespace(rest);
        
        if (strlen(command) > 0) {
            if (!handle_log_execute(command)) {
                if (strstr(command, "log") != command) {
                    add_to_history(command);
                }
                
                if (parse_command(command, &cmd) == 0) {
                    execute_shell_command(&cmd);
                    cleanup_command(&cmd);
                } else {
                    printf("Invalid Syntax!\n");
                }
            }
        }
        
        rest = semicolon + 1;
    }
    
    command = trim_whitespace(rest);
    if (strlen(command) > 0) {
        if (!handle_log_execute(command)) {
            if (strstr(command, "log") != command) {
                add_to_history(command);
            }
            
            if (parse_command(command, &cmd) == 0) {
                execute_shell_command(&cmd);
                cleanup_command(&cmd);
            } else {
                printf("Invalid Syntax!\n");
            }
        }
    }
    
    free(input_copy);
    return 0;
}
//############## LLM Generated Code Begins ##############
int handle_log_execute(const char *input) {
    if (strncmp(input, "log execute ", 12) == 0) {
        char *args_str = (char*)(input + 12);
        char *pipe_pos = strchr(args_str, '|');
        
        if (pipe_pos != NULL) {
            *pipe_pos = '\0';
            int index = atoi(trim_whitespace(args_str)) - 1;
            char *pipe_command = trim_whitespace(pipe_pos + 1);
            
            char *hist_cmd = get_history_command(index);
            if (hist_cmd != NULL) {
                printf("%s\n", hist_cmd);
                
                char full_command[MAX_INPUT_SIZE];
                snprintf(full_command, sizeof(full_command), "%s | %s", hist_cmd, pipe_command);
                
                shell_cmd_t cmd;
                if (parse_command(full_command, &cmd) == 0) {
                    execute_shell_command(&cmd);
                    cleanup_command(&cmd);
                }
            }
            return 1;
        } else {
            int index = atoi(trim_whitespace(args_str)) - 1;
            char *hist_cmd = get_history_command(index);
            if (hist_cmd != NULL) {
                printf("%s\n", hist_cmd);
                
                shell_cmd_t cmd;
                if (parse_command(hist_cmd, &cmd) == 0) {
                    execute_shell_command(&cmd);
                    cleanup_command(&cmd);
                }
            }
            return 1;
        }
    }
    return 0;
}
//############## LLM Generated Code Ends ##############

int init_shell(void) {
    shell_pid = getpid();
    
    if (getcwd(home_dir, sizeof(home_dir)) == NULL) {
        perror("getcwd");
        return -1;
    }
    
    strcpy(current_dir, home_dir);
    strcpy(prev_dir, "");
    
    setup_signal_handlers();
    init_job_system();
    load_history();
    
    return 0;
}

void display_prompt(void) {
    char hostname[256];
    char username[256];
    char display_path[MAX_PATH];
    struct passwd *pw = getpwuid(getuid());
    
    if (pw) {
        strcpy(username, pw->pw_name);
    } else {
        strcpy(username, "unknown");
    }
    
    if (gethostname(hostname, sizeof(hostname)) != 0) {
        strcpy(hostname, "unknown");
    }
    
    get_display_path(display_path);
    
    printf("<%s@%s:%s> ", username, hostname, display_path);
    fflush(stdout);
}

void cleanup_command(shell_cmd_t *cmd) {
    if (cmd->groups) {
        for (int i = 0; i < cmd->group_count; i++) {
            if (cmd->groups[i].commands) {
                for (int j = 0; j < cmd->groups[i].cmd_count; j++) {
                    atomic_cmd_t *atomic = &cmd->groups[i].commands[j];
                    if (atomic->name) free(atomic->name);
                    if (atomic->input_file) free(atomic->input_file);
                    if (atomic->output_file) free(atomic->output_file);
                    if (atomic->args) {
                        for (int k = 0; k < atomic->arg_count; k++) {
                            if (atomic->args[k]) free(atomic->args[k]);
                        }
                        free(atomic->args);
                    }
                }
                free(cmd->groups[i].commands);
            }
        }
        free(cmd->groups);
    }
    memset(cmd, 0, sizeof(shell_cmd_t));
}
