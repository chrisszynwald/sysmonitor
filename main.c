#include "sysmonitor.h"
#include <string.h>
#include <unistd.h>
#include <time.h>

volatile sig_atomic_t interrupt = 0;
static void set_interrupt(int sig) {(void)sig; interrupt = 1;}

AppConfig config = {DEFAULT_INTERVAL, 0};
SystemStats stats = {0};
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

int main(int argc, char **argv) {
    signal(SIGINT, set_interrupt);
    if(parse_args(argc, argv) != 0) {return -1;};
    
    FILE *logf = NULL;
    if (config.log_enable) {
        logf = fopen(DEFAULT_LOGPATH, "a");
    }

    pthread_t t_cpu, t_mem, t_proc;
    pthread_create(&t_cpu, NULL, cpu_stats, NULL);
    pthread_create(&t_mem, NULL, mem_stats, NULL);
    pthread_create(&t_proc, NULL, proc_stats, NULL);

    while (!interrupt) {
        print_stats();

        //only execute if log is enabled
        if (logf) {
            char ts[32];
            time_t now = time(NULL);
            struct tm lt;
            localtime_r(&now, &lt);
            strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &lt);
            fprintf(logf, "[%s] CPU=%.2f%% MEM=%.2f/%.2fGB RUNNING=%d\n", 
                    ts, stats.cpu_used, stats.mem_used, stats.mem_total, stats.running_procs);
            fflush(logf);
        }

        usleep(config.interval);
    }
    pthread_join(t_cpu, NULL); // cleanup threads and file before exit
    pthread_join(t_mem, NULL);
    pthread_join(t_proc, NULL);
    if (logf) fclose(logf);
    return 0;
}
