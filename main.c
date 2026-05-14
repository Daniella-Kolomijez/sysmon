#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "sysmon.h"

#define REFRESH_INTERVAL 2  /* seconds between updates */

static volatile int running = 1;

void handle_signal(int sig) {
    (void)sig;
    running = 0;
}

void clear_screen(void) {
    printf("\033[H\033[J");
}

void print_header(void) {
    printf("\033[1;36m");
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║           SYSMON - System Monitor v1.0           ║\n");
    printf("╚══════════════════════════════════════════════════╝\n");
    printf("\033[0m");
    printf("  Refresh: %ds  |  Press Ctrl+C to exit\n\n", REFRESH_INTERVAL);
}

int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    CPUStats prev_cpu, curr_cpu;
    NetStats prev_net, curr_net;

    /* Prime the first CPU and network readings */
    read_cpu_stats(&prev_cpu);
    read_net_stats(&prev_net);
    sleep(1);

    while (running) {
        clear_screen();
        print_header();

        /* CPU */
        read_cpu_stats(&curr_cpu);
        double cpu_pct = calc_cpu_percent(&prev_cpu, &curr_cpu);
        double cpu_temp = read_cpu_temp();
        print_cpu(cpu_pct, cpu_temp);
        prev_cpu = curr_cpu;

        /* Memory */
        MemInfo mem;
        read_mem_info(&mem);
        print_mem(&mem);

        /* Disk */
        DiskStats disk;
        read_disk_stats(&disk);
        print_disk(&disk);

        /* Network */
        read_net_stats(&curr_net);
        print_net(&prev_net, &curr_net, REFRESH_INTERVAL);
        prev_net = curr_net;

        fflush(stdout);
        sleep(REFRESH_INTERVAL);
    }

    printf("\n\033[1;33mSysmon exited cleanly.\033[0m\n");
    return 0;
}
