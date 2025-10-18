#ifndef SYSMONITOR_H
#define SYSMONITOR_H

#include <pthread.h>
#include <signal.h>
#include <stdio.h>

#define DEFAULT_INTERVAL 1000000 //us
#define DEFAULT_LOGPATH "sysmonitor.log"

typedef struct {
    unsigned int interval;  
    int log_enable;
} AppConfig;

typedef struct {
    double cpu_used;      
    double mem_used;      
    double mem_total;     
    int running_procs; 
} SystemStats;

extern AppConfig config; 
extern SystemStats stats;  
extern pthread_mutex_t lock;   
extern volatile sig_atomic_t interrupt; //global flag

int parse_args(int argc, char **argv);  
void print_stats(void);                  
void *cpu_stats(void *arg);
void *mem_stats(void *arg);
void *proc_stats(void *arg);

#endif
