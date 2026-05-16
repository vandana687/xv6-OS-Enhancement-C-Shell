#include "builtins.h"
#include "utils.h"
#include "background.h"
#include <ctype.h>
#include <sys/stat.h>
#include <dirent.h>

static char history[MAX_HISTORY][MAX_INPUT_SIZE];
static int history_count = 0;
static int history_start = 0;

const char* builtin_names[] = {
    "hop", "reveal", "log", "activities", "ping", "fg", "bg", "echo", NULL
};

int is_builtin(const char *name) {
    for (int i = 0; builtin_names[i] != NULL; i++) {
        if (strcmp(name, builtin_names[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int execute_builtin(atomic_cmd_t *cmd) {
    if (strcmp(cmd->name, "hop") == 0) {
        return builtin_hop(cmd->args);
    } else if (strcmp(cmd->name, "reveal") == 0) {
        return builtin_reveal(cmd->args);
    } else if (strcmp(cmd->name, "log") == 0) {
        return builtin_log(cmd->args);
    } else if (strcmp(cmd->name, "activities") == 0) {
        return builtin_activities(cmd->args);
    } else if (strcmp(cmd->name, "ping") == 0) {
        return builtin_ping(cmd->args);
    } else if (strcmp(cmd->name, "fg") == 0) {
        return builtin_fg(cmd->args);
    } else if (strcmp(cmd->name, "bg") == 0) {
        return builtin_bg(cmd->args);
    } else if (strcmp(cmd->name, "echo") == 0) {
        return builtin_echo(cmd->args);
    }
    return -1;
}

int builtin_echo(char **args) {
    for (int i = 1; args[i] != NULL; i++) {
        if (i > 1) printf(" ");
        
        char *arg = args[i];
       
        if ((arg[0] == '\'' && arg[strlen(arg)-1] == '\'') ||
            (arg[0] == '"' && arg[strlen(arg)-1] == '"')) {
           
            arg[strlen(arg)-1] = '\0'; 
            printf("%s", arg + 1); 
        } else {
            printf("%s", arg);
        }
    }
    printf("\n");
    return 0;
}

int builtin_hop(char **args) {
    char new_dir[MAX_PATH];
    
  
    if (args[1] != NULL && args[2] != NULL) {
        return 0; 
    }
    
    if (args[1] == NULL || strcmp(args[1], "~") == 0) {
        strncpy(new_dir, home_dir, sizeof(new_dir) - 1);
        new_dir[sizeof(new_dir) - 1] = '\0';
    } else if (strcmp(args[1], "-") == 0) {
        
        if (strlen(prev_dir) == 0 || strcmp(prev_dir, current_dir) == 0) {
            return 0;
        }
        strncpy(new_dir, prev_dir, sizeof(new_dir) - 1);
        new_dir[sizeof(new_dir) - 1] = '\0';
    } else if (strcmp(args[1], ".") == 0) {
        return 0;
    } else if (strcmp(args[1], "..") == 0) {
        char temp_dir[MAX_PATH];
        strncpy(temp_dir, current_dir, sizeof(temp_dir) - 1);
        temp_dir[sizeof(temp_dir) - 1] = '\0';
        
        char *last_slash = strrchr(temp_dir, '/');
        if (last_slash != NULL && last_slash != temp_dir) {
            *last_slash = '\0';
            strncpy(new_dir, temp_dir, sizeof(new_dir) - 1);
            new_dir[sizeof(new_dir) - 1] = '\0';
        } else {
            strcpy(new_dir, "/");
        }
    } else {
        if (args[1][0] == '/') {
            strncpy(new_dir, args[1], sizeof(new_dir) - 1);
            new_dir[sizeof(new_dir) - 1] = '\0';
        } else {
            size_t current_len = strlen(current_dir);
            size_t arg_len = strlen(args[1]);
            if (current_len + arg_len + 2 > sizeof(new_dir)) {
                printf("Path too long!\n");
                return -1;
            }
            strcpy(new_dir, current_dir);
            if (current_dir[strlen(current_dir)-1] != '/') {
                strcat(new_dir, "/");
            }
            strcat(new_dir, args[1]);
        }
    }
    
    if (chdir(new_dir) == 0) {
        strncpy(prev_dir, current_dir, sizeof(prev_dir) - 1);
        prev_dir[sizeof(prev_dir) - 1] = '\0';
        
       
        if (getcwd(current_dir, sizeof(current_dir)) == NULL) {
            strncpy(current_dir, new_dir, sizeof(current_dir) - 1);
            current_dir[sizeof(current_dir) - 1] = '\0';
        }
        return 0;
    } else {
        printf("No such directory!\n");
        return -1;
    }
}

int builtin_reveal(char **args) {
    char target_dir[MAX_PATH];
    int show_hidden = 0;
    int line_format = 0;
    int arg_start = 1;
    int arg_count = 0;
    
   
    while (args[arg_count] != NULL) arg_count++;
    
    
    while (args[arg_start] != NULL && args[arg_start][0] == '-' && strlen(args[arg_start]) > 1) {
        char *flag_str = args[arg_start] + 1;
        for (int i = 0; flag_str[i] != '\0'; i++) {
            if (flag_str[i] == 'a') {
                show_hidden = 1;
            } else if (flag_str[i] == 'l') {
                line_format = 1;
            }
        }
        arg_start++;
    }
    
   
    if (arg_count > 4) {
        printf("reveal: Invalid Syntax!\n");
        return -1;
    }
    
   
    if (args[arg_start] == NULL) {
        strncpy(target_dir, current_dir, sizeof(target_dir) - 1);
        target_dir[sizeof(target_dir) - 1] = '\0';
    } else if (strcmp(args[arg_start], "~") == 0) {
        strncpy(target_dir, home_dir, sizeof(target_dir) - 1);
        target_dir[sizeof(target_dir) - 1] = '\0';
    } else if (strcmp(args[arg_start], "-") == 0) {
         
        if (strlen(prev_dir) == 0 || strcmp(prev_dir, current_dir) == 0) {
            printf("No such directory!\n");
            return -1;
        }
        strncpy(target_dir, prev_dir, sizeof(target_dir) - 1);
        target_dir[sizeof(target_dir) - 1] = '\0';
    } else if (args[arg_start][0] == '/') {
        strncpy(target_dir, args[arg_start], sizeof(target_dir) - 1);
        target_dir[sizeof(target_dir) - 1] = '\0';
    } else {
        size_t current_len = strlen(current_dir);
        size_t arg_len = strlen(args[arg_start]);
        if (current_len + arg_len + 2 > sizeof(target_dir)) {
            printf("Path too long!\n");
            return -1;
        }
        strcpy(target_dir, current_dir);
        if (current_dir[strlen(current_dir)-1] != '/') {
            strcat(target_dir, "/");
        }
        strcat(target_dir, args[arg_start]);
    }
    
    DIR *dir = opendir(target_dir);
    if (dir == NULL) {
        printf("No such directory!\n");
        return -1;
    }
    
   
    struct dirent **entries;
    int n = scandir(target_dir, &entries, NULL, alphasort);
    
    if (n < 0) {
        printf("No such directory!\n");
        closedir(dir);
        return -1;
    }
    
   
    for (int i = 0; i < n; i++) {
        if (!show_hidden && entries[i]->d_name[0] == '.') {
            free(entries[i]);
            continue;
        }
        
        if (line_format) {
            printf("%s\n", entries[i]->d_name);
        } else {
            printf("%s ", entries[i]->d_name);
        }
        free(entries[i]);
    }
    
    if (!line_format) {
        printf("\n");
    }
    
    free(entries);
    closedir(dir);
    return 0;
}

int builtin_log(char **args) {
    if (args[1] == NULL) {
       
        for (int i = history_count - 1; i >= 0; i--) {
            int idx = (history_start + i) % MAX_HISTORY;
            printf("%s\n", history[idx]);
        }
    } else if (strcmp(args[1], "purge") == 0) {
        
        history_count = 0;
        history_start = 0;
        save_history();
    } else if (strcmp(args[1], "execute") == 0 && args[2] != NULL) {
       
        int index = atoi(args[2]) - 1;
        if (index >= 0 && index < history_count) {
            int actual_idx = (history_start + history_count - 1 - index) % MAX_HISTORY;
            printf("%s\n", history[actual_idx]);
            return 2; 
        }
    }
    return 0;
}

int builtin_activities(char **args) {
    (void)args; 
    print_activities();
    return 0;
}

int builtin_ping(char **args) {
    if (args[1] == NULL || args[2] == NULL) {
        printf("Invalid syntax!\n");
        return -1;
    }
    
    char *endptr;
    long pid_long = strtol(args[1], &endptr, 10);
    if (*endptr != '\0' || pid_long <= 0) {
        printf("Invalid syntax!\n");
        return -1;
    }
    
    long signal_long = strtol(args[2], &endptr, 10);
    if (*endptr != '\0') {
        printf("Invalid syntax!\n");
        return -1;
    }
    
    pid_t pid = (pid_t)pid_long;
    int signal_num = (int)(signal_long % 32);
    
    if (kill(pid, signal_num) == 0) {
        printf("Sent signal %d to process with pid %d\n", signal_num, pid);
        return 0;
    } else {
        printf("No such process found\n");
        return -1;
    }
}

int builtin_fg(char **args) {
    int job_id;
    job_t *job;
    
    if (args[1] == NULL) {
      
        if (get_job_count() == 0) {
            printf("No such job\n");
            return -1;
        }
        job = get_most_recent_job();
    } else {
        job_id = atoi(args[1]);
        job = get_job_by_id(job_id);
        if (job == NULL) {
            printf("No such job\n");
            return -1;
        }
    }
    
    printf("%s\n", job->command);
    
   
    if (job->status == 1) {
        kill(job->pid, SIGCONT);
    }
    
   
    foreground_pid = job->pid;
    
    
    remove_job_by_id(job->job_id);
    
   
    int status;
    waitpid(foreground_pid, &status, 0);
    foreground_pid = 0;
    
    return 0;
}

int builtin_bg(char **args) {
    int job_id;
    job_t *job;
    
    if (args[1] == NULL) {
        if (get_job_count() == 0) {
            printf("No such job\n");
            return -1;
        }
        job = get_most_recent_job();
    } else {
        job_id = atoi(args[1]);
        job = get_job_by_id(job_id);
        if (job == NULL) {
            printf("No such job\n");
            return -1;
        }
    }
    
    if (job->status == 0) {
        printf("Job already running\n");
        return 0;
    }
    
   
    if (kill(job->pid, SIGCONT) == 0) {
        job->status = 0; 
        printf("[%d] %s &\n", job->job_id, job->command);
        return 0;
    } else {
        printf("No such job\n");
        return -1;
    }
}

void load_history(void) {
    FILE *file = fopen(".shell_history", "r");
    if (file == NULL) {
        return; 
    }
    
    char line[MAX_INPUT_SIZE];
    history_count = 0;
    history_start = 0;
    
    while (fgets(line, sizeof(line), file) && history_count < MAX_HISTORY) {
       
        line[strcspn(line, "\n")] = 0;
        strncpy(history[history_count], line, MAX_INPUT_SIZE - 1);
        history[history_count][MAX_INPUT_SIZE - 1] = '\0';
        history_count++;
    }
    
    fclose(file);
}

void save_history(void) {
    FILE *file = fopen(".shell_history", "w");
    if (file == NULL) {
        return;
    }
    
    for (int i = 0; i < history_count; i++) {
        int idx = (history_start + i) % MAX_HISTORY;
        fprintf(file, "%s\n", history[idx]);
    }
    
    fclose(file);
}

void add_to_history(const char *command) {
   
    if (history_count > 0) {
        int prev_idx = (history_start + history_count - 1) % MAX_HISTORY;
        if (strcmp(history[prev_idx], command) == 0) {
            return;
        }
    }
    
    if (history_count < MAX_HISTORY) {
        
        int idx = (history_start + history_count) % MAX_HISTORY;
        strncpy(history[idx], command, MAX_INPUT_SIZE - 1);
        history[idx][MAX_INPUT_SIZE - 1] = '\0';
        history_count++;
    } else {
       
        strncpy(history[history_start], command, MAX_INPUT_SIZE - 1);
        history[history_start][MAX_INPUT_SIZE - 1] = '\0';
        history_start = (history_start + 1) % MAX_HISTORY;
    }
    
    save_history();
}


char* get_history_command(int index) {
    if (index >= 0 && index < history_count) {
        int actual_idx = (history_start + history_count - 1 - index) % MAX_HISTORY;
        return history[actual_idx];
    }
    return NULL;
}