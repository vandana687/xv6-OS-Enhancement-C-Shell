#include "signals.h"
#include "shell.h"
#include "background.h"
//############## LLM Generated Code Begins ##############
void setup_signal_handlers(void) {
    struct sigaction sa_int, sa_tstp;
    
    
    sa_int.sa_handler = sigint_handler;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa_int, NULL);
    
   
    sa_tstp.sa_handler = sigtstp_handler;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa_tstp, NULL);
}
//############## LLM Generated Code Ends ##############
void sigint_handler(int sig) {
    (void)sig;
    
    if (foreground_pid > 0) {
        kill(-foreground_pid, SIGINT);
    }
    
    printf("\n");
    fflush(stdout);
}

void sigtstp_handler(int sig) {
    (void)sig; 
    
    if (foreground_pid > 0) {
        kill(-foreground_pid, SIGTSTP);
        
        
        add_background_job(foreground_pid, "unknown");
        job_t *job = get_job_by_pid(foreground_pid);
        if (job != NULL) {
            job->status = 1; 
            printf("\n[%d] Stopped %s\n", job->job_id, job->command);
        }
        
        foreground_pid = 0;
    }
    
    fflush(stdout);
}