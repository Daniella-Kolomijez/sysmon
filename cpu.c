#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include "sysmon.h"

int read_cpu_stats(CPUStats *s) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return -1;
    if (fscanf(f, "cpu %lu %lu %lu %lu %lu %lu %lu %lu",
               &s->user, &s->nice, &s->system, &s->idle,
               &s->iowait, &s->irq, &s->softirq, &s->steal) != 8) {
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

double calc_cpu_percent(const CPUStats *prev, const CPUStats *curr) {
    uint64_t prev_idle  = prev->idle + prev->iowait;
    uint64_t curr_idle  = curr->idle + curr->iowait;
    uint64_t prev_total = prev->user + prev->nice + prev->system + prev_idle
                        + prev->irq + prev->softirq + prev->steal;
    uint64_t curr_total = curr->user + curr->nice + curr->system + curr_idle
                        + curr->irq + curr->softirq + curr->steal;

    uint64_t total_delta = curr_total - prev_total;
    uint64_t idle_delta  = curr_idle  - prev_idle;

    if (total_delta == 0) return 0.0;
    return 100.0 * (double)(total_delta - idle_delta) / (double)total_delta;
}

double read_cpu_temp(void) {
    /* Try hwmon sensors first (most desktop/laptop systems) */
    const char *hwmon_base = "/sys/class/hwmon";
    DIR *dir = opendir(hwmon_base);
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_name[0] == '.') continue;
            char path[512];
            snprintf(path, sizeof(path), "%s/%s/temp1_input", hwmon_base, entry->d_name);
            FILE *f = fopen(path, "r");
            if (f) {
                int millideg;
                if (fscanf(f, "%d", &millideg) == 1) {
                    fclose(f);
                    closedir(dir);
                    return millideg / 1000.0;
                }
                fclose(f);
            }
        }
        closedir(dir);
    }

    /* Fallback: thermal zones (Raspberry Pi, ARM boards) */
    FILE *f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (f) {
        int millideg;
        if (fscanf(f, "%d", &millideg) == 1) {
            fclose(f);
            return millideg / 1000.0;
        }
        fclose(f);
    }

    return -1.0;
}

void print_cpu(double pct, double temp_c) {
    printf("\033[1;33m▶ CPU\033[0m\n");
    print_bar("Usage", pct, 40);
    if (temp_c >= 0.0)
        printf("   Temperature : %.1f°C\n", temp_c);
    else
        printf("   Temperature : n/a (no sensor found)\n");
    printf("\n");
}
