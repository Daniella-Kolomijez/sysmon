#include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
#include <unistd.h>
#include <signal.h>
#include "sysmon.h"
#include <termios.h>

#define REFRESH_INTERVAL 5  /* seconds between updates */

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
    printf("║           SYSMON - System Monitor v2.0           ║\n");
    printf("╚══════════════════════════════════════════════════╝\n");
    printf("\033[0m");
    printf("  Refresh: %ds  |  Press Ctrl+C to exit\n\n", REFRESH_INTERVAL);
}

/* Save original terminal settings */
static struct termios orig_termios;

void enable_raw_mode(void) {
    struct termios raw;
    tcgetattr(STDIN_FILENO, &orig_termios);  /* save original */
    raw = orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO);        /* disable line buffering & echo */
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);  /* restore original */
}

int key_pressed(void) {
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1 && c == 'q') {
        return 1;
    }
    return 0;
}

int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    enable_raw_mode();

    CPUStats    prev_cpu, curr_cpu;
    NetStats    prev_net, curr_net;

    /* Prime the first CPU and network readings */
    read_cpu_stats(&prev_cpu);
    read_net_stats(&prev_net);
    sleep(1);

    while (running) {
        if (key_pressed()) { break; }
        clear_screen();
        print_header();

        /* CPU */
        read_cpu_stats(&curr_cpu);
        double cpu_pct  = calc_cpu_percent(&prev_cpu, &curr_cpu);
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

        /* Thermal */
        ThermalInfo thermal;
        read_thermal_info(&thermal);
        print_thermal(&thermal);

        fflush(stdout);
        sleep(REFRESH_INTERVAL);
    }

    disable_raw_mode();
    printf("\n\033[1;33mSysmon exited cleanly.\033[0m\n");
    return 0;
}
