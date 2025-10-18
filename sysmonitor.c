#define _DEFAULT_SOURCE
#include "sysmonitor.h"
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int parse_args(int argc, char **argv) {
    config.interval   = DEFAULT_INTERVAL;
    config.log_enable = 0;

    for (int i = 1; i < argc; i++) {
        if ((strcmp(argv[i], "--interval") == 0) && i + 1 < argc) {
            int interval = atoi(argv[++i]);
            if(interval <= 0){
                fprintf(stderr, "Usage: %s [--interval (sec)] Invalid interval value\n", argv[0]);    
                return -1;
            }
            config.interval = interval * 1000000; //convert to us
        } else if ((strcmp(argv[i], "--log") == 0)) {
            config.log_enable = 1;
        } else {
            fprintf(stderr, "Usage: %s [--interval (sec)] [--log]\n", argv[0]);
            return -1;
        }
    }
    return 0;
}

void print_stats(void) {
    pthread_mutex_lock(&lock);
    SystemStats snapshot = stats;
    pthread_mutex_unlock(&lock);

    printf("\033[H\033[J");
    printf("-------------------------------------\n");
    printf("SYSMONITOR - interval = %u (sec)\n", config.interval/1000000);
    printf("CPU:  %.2f%%\n", snapshot.cpu_used);
    printf("MEM:  %.2f / %.2f GB (%.1f%%)\n",
    snapshot.mem_used, snapshot.mem_total, (100 * (snapshot.mem_used / snapshot.mem_total)));
    printf("RUNNING PROCS: %d\n", snapshot.running_procs);
    printf("\n(Press Ctrl+C to exit)\n");
    printf("-------------------------------------\n");
}

void *cpu_stats(void *arg) {
    (void)arg;

    static unsigned long long total_old = 0, idle_old = 0; //store last values

    while (!interrupt) {
        FILE *fp = fopen("/proc/stat", "r");
        if (!fp){
            usleep(config.interval);
            continue;
        }

        char buf[256];
        if (!fgets(buf, sizeof buf, fp)){
            fclose(fp); 
            usleep(config.interval); 
            continue; 
        }
        fclose(fp);

        unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
        char label[5];
        if (sscanf(buf, "%4s %llu %llu %llu %llu %llu %llu %llu %llu",
                label, &user, &nice, &system, &idle,
                &iowait, &irq, &softirq, &steal) >= 5) {

            unsigned long long idle_new = idle + iowait;
            unsigned long long total_new  = idle_new + user + nice + system + irq + softirq + steal;
            
            unsigned long long total_delta = total_new - total_old;
            unsigned long long idle_delta  = idle_new  - idle_old;

            double cpu = 100.0 * (double)(total_delta - idle_delta) / (double)total_delta;
            pthread_mutex_lock(&lock);
            stats.cpu_used = cpu;
            pthread_mutex_unlock(&lock);

            total_old = (unsigned long long) total_new;
            idle_old = (unsigned long long) idle_new;
        }

        usleep(config.interval); //1000ms for default interval, /proc/stat reported at 10ms intervals
    }
    return NULL;
}

void *mem_stats(void *arg) {
    (void)arg;

    while (!interrupt) {
        FILE *fp = fopen("/proc/meminfo", "r");
        if (!fp) {
            usleep(config.interval); continue; 
        }

        unsigned long long total_kb = 0, avail_kb = 0;
        char key[64], unit[16];
        unsigned long long val;

        while (fscanf(fp, "%63s %llu %15s", key, &val, unit) == 3) {
            if (strcmp(key, "MemTotal:") == 0) total_kb = val;
            else if (strcmp(key, "MemAvailable:") == 0) avail_kb = val;
            if (total_kb && avail_kb) break;
        }
        fclose(fp);

        double total_gb = total_kb / (1024.0 * 1024.0);
        double used_gb  = (total_kb - avail_kb) / (1024.0 * 1024.0);

        pthread_mutex_lock(&lock);
        stats.mem_total = total_gb;
        stats.mem_used  = used_gb;
        pthread_mutex_unlock(&lock);

        usleep(config.interval);
    }
    return NULL;
}

void *proc_stats(void *arg) {
    (void)arg;

    while (!interrupt) {
        int count = 0;
        DIR *proc_dir = opendir("/proc");
        if (proc_dir) {
            struct dirent *entry;
            while ((entry = readdir(proc_dir))) {
                if (entry->d_name[0] < '0' || entry->d_name[0] > '9') {
                    continue;
                } 

                char path[512];
                snprintf(path, sizeof path, "/proc/%s/stat", entry->d_name);
                FILE *file = fopen(path, "r");
                if (!file) {
                    continue;
                }

                int pid;
                char proc_name[256], state;
                //check fields and assert that state is running
                if ((fscanf(file, "%d (%255[^)]) %c", &pid, proc_name, &state) == 3) && (state == 'R')) { 
                    count++;
                }
                fclose(file);
            }
            closedir(proc_dir);
        }
        pthread_mutex_lock(&lock);
        stats.running_procs = count;
        pthread_mutex_unlock(&lock);

        usleep(config.interval);
    }
    return NULL;
}
