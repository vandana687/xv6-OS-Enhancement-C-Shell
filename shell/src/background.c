#include "background.h"
#include <sys/wait.h>
#include <signal.h>

static job_t jobs[MAX_JOBS];
static int job_count = 0;
static int next_job_id = 1;

void init_job_system(void) {
    job_count = 0;
    next_job_id = 1;
    memset(jobs, 0, sizeof(jobs));
}

int add_background_job(pid_t pid, const char *command) {
    if (job_count >= MAX_JOBS) {
        return -1;
    }
    
    jobs[job_count].job_id = next_job_id++;
    jobs[job_count].pid = pid;
    strncpy(jobs[job_count].command, command, MAX_INPUT_SIZE - 1);
    jobs[job_count].command[MAX_INPUT_SIZE - 1] = '\0';
    jobs[job_count].status = 0; 
    job_count++;
    
    return jobs[job_count - 1].job_id;
}

void remove_job(int job_id) {
    remove_job_by_id(job_id);
}

void remove_job_by_id(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].job_id == job_id) {
            
            for (int j = i; j < job_count - 1; j++) {
                jobs[j] = jobs[j + 1];
            }
            job_count--;
            return;
        }
    }
}
//############## LLM Generated Code Ends ##############

void check_background_jobs(void) {
    for (int i = 0; i < job_count; ) {
        int status;
        pid_t result = waitpid(jobs[i].pid, &status, WNOHANG);
        
        if (result == jobs[i].pid) {
 
            if (WIFEXITED(status)) {
                printf("%s with pid %d exited normally\n", 
                       jobs[i].command, jobs[i].pid);
            } else {
                printf("%s with pid %d exited abnormally\n", 
                       jobs[i].command, jobs[i].pid);
            }
            fflush(stdout);
            
           
            for (int j = i; j < job_count - 1; j++) {
                jobs[j] = jobs[j + 1];
            }
            job_count--;

        } else if (result == 0) {
            
            if (kill(jobs[i].pid, 0) == 0) {
                
                char proc_path[256];
                snprintf(proc_path, sizeof(proc_path), "/proc/%d/stat", jobs[i].pid);
                FILE *f = fopen(proc_path, "r");
                if (f) {
                    char state;
                    if (fscanf(f, "%*d %*s %c", &state) == 1) {
                        if (state == 'T') {
                            jobs[i].status = 1; 
                        }
                    }
                    fclose(f);
                }
            } else {

                for (int j = i; j < job_count - 1; j++) {
                    jobs[j] = jobs[j + 1];
                }
                job_count--;
                continue; 
            }
            i++; 
        } else {

            i++;
        }
    }
}
//############## LLM Generated Code Ends ##############
int get_job_count(void) {
    return job_count;
}

job_t* get_job_by_id(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].job_id == job_id) {
            return &jobs[i];
        }
    }
    return NULL;
}

job_t* get_job_by_pid(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid) {
            return &jobs[i];
        }
    }
    return NULL;
}

job_t* get_most_recent_job(void) {
    if (job_count == 0) {
        return NULL;
    }
    return &jobs[job_count - 1];
}

void kill_all_jobs(void) {
    for (int i = 0; i < job_count; i++) {
        kill(jobs[i].pid, SIGKILL);
    }
    job_count = 0;
}

void print_activities(void) {
    
    job_t *sorted_jobs[MAX_JOBS];
    int count = 0;
    
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].status != 2) { 
            sorted_jobs[count++] = &jobs[i];
        }
    }
    
    
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (strcmp(sorted_jobs[j]->command, sorted_jobs[j + 1]->command) > 0) {
                job_t *temp = sorted_jobs[j];
                sorted_jobs[j] = sorted_jobs[j + 1];
                sorted_jobs[j + 1] = temp;
            }
        }
    }
    
    
    for (int i = 0; i < count; i++) {
        const char *state = (sorted_jobs[i]->status == 0) ? "Running" : "Stopped";
        printf("[%d] : %s - %s\n", 
               sorted_jobs[i]->pid, sorted_jobs[i]->command, state);
    }
}