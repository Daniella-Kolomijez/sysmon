#ifndef SYSMON_H
#define SYSMON_H

#include <stdint.h>

/* ── CPU ─────────────────────────────────────────────── */
typedef struct {
    uint64_t user, nice, system, idle, iowait, irq, softirq, steal;
} CPUStats;

int    read_cpu_stats(CPUStats *s);
double calc_cpu_percent(const CPUStats *prev, const CPUStats *curr);
double read_cpu_temp(void);      /* returns -1.0 if unavailable */
void   print_cpu(double pct, double temp_c);

/* ── Memory ──────────────────────────────────────────── */
typedef struct {
    uint64_t total_kb, free_kb, available_kb, buffers_kb, cached_kb;
} MemInfo;

int  read_mem_info(MemInfo *m);
void print_mem(const MemInfo *m);

/* ── Disk ────────────────────────────────────────────── */
typedef struct {
    char     device[32];
    uint64_t reads_completed, writes_completed;
    uint64_t read_sectors, write_sectors;
} DiskStats;

int  read_disk_stats(DiskStats *d);   /* reads first non-loop block device */
void print_disk(const DiskStats *d);

/* ── Network ─────────────────────────────────────────── */
typedef struct {
    char     iface[32];
    uint64_t rx_bytes, tx_bytes;
    uint64_t rx_packets, tx_packets;
} NetStats;

int  read_net_stats(NetStats *n);     /* reads first non-loopback interface */
void print_net(const NetStats *prev, const NetStats *curr, int interval_sec);

/* ── Shared helpers ──────────────────────────────────── */
void print_bar(const char *label, double pct, int width);

#endif /* SYSMON_H */
