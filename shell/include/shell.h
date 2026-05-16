#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <fcntl.h>
#include <signal.h>
#include <pwd.h>
#include <dirent.h>

#define MAX_INPUT_SIZE 4096
#define MAX_ARGS 256
#define MAX_HISTORY 15
#define MAX_JOBS 100
#define MAX_PATH 1024


extern char home_dir[MAX_PATH];
extern char prev_dir[MAX_PATH];
extern char current_dir[MAX_PATH];
extern pid_t shell_pid;
extern pid_t foreground_pid;


typedef struct {
    char *name;
    char **args;
    int arg_count;
    char *input_file;
    char *output_file;
    int append_output;
} atomic_cmd_t;


typedef struct {
    atomic_cmd_t *commands;
    int cmd_count;
} cmd_group_t;


typedef struct {
    cmd_group_t *groups;
    int group_count;
    int is_background;
    int sequential; 
} shell_cmd_t;


typedef struct {
    int job_id;
    pid_t pid;
    char command[MAX_INPUT_SIZE];
    int status; 
} job_t;


int init_shell(void);
void display_prompt(void);
int parse_command(const char *input, shell_cmd_t *cmd);
int execute_shell_command(shell_cmd_t *cmd);
void cleanup_command(shell_cmd_t *cmd);
void check_background_jobs(void);

#endif