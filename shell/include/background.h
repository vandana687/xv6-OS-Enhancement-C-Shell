#ifndef BACKGROUND_H
#define BACKGROUND_H

#include "shell.h"

void init_job_system(void);
int add_background_job(pid_t pid, const char *command);
void remove_job(int job_id);
void remove_job_by_id(int job_id);
void check_background_jobs(void);
int get_job_count(void);
job_t* get_job_by_id(int job_id);
job_t* get_job_by_pid(pid_t pid);
job_t* get_most_recent_job(void);
void kill_all_jobs(void);
void print_activities(void);

#endif