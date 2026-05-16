#ifndef SYSMON_H
#define SYSMON_H

#include <stdint.h>

/* — CPU ————————————————————————————————————————— */
typedef struct {
    uint64_t user, nice, system, idle, iowait, irq, softirq, steal;
} CPUStats;

int    read_cpu_stats(CPUStats *s);
double calc_cpu_percent(const CPUStats *prev, const CPUStats *curr);
double read_cpu_temp(void);     /* returns -1.0 if unavailable */
void   print_cpu(double pct, double temp_c);

/* — Memory —————————————————————————————————————— */
typedef struct {
    uint64_t total_kb, free_kb, available_kb, buffers_kb, cached_kb;
} MemInfo;

int  read_mem_info(MemInfo *m);
void print_mem(const MemInfo *m);

/* — Disk ———————————————————————————————————————— */
typedef struct {
    char     device[32];
    uint64_t reads_completed, writes_completed;
    uint64_t read_sectors, write_sectors;
} DiskStats;

int  read_disk_stats(DiskStats *d);   /* reads first non-loop block device */
void print_disk(const DiskStats *d);

/* — Network ————————————————————————————————————— */
typedef struct {
    char     iface[32];
    uint64_t rx_bytes, tx_bytes;
    uint64_t rx_packets, tx_packets;
} NetStats;

int  read_net_stats(NetStats *n);     /* reads first non-loopback interface */
void print_net(const NetStats *prev, const NetStats *curr, int interval_sec);

/* — Thermal ————————————————————————————————————— */
/*
 * Sources:
 *   package_temp_c : /sys/class/hwmon/hwmon4/temp1_input  (coretemp, Package id 0)
 *   core_temp_c[0] : /sys/class/hwmon/hwmon4/temp2_input  (coretemp, Core 0)
 *   core_temp_c[1] : /sys/class/hwmon/hwmon4/temp3_input  (coretemp, Core 1)
 *   fan_rpm        : /sys/class/hwmon/hwmon3/fan1_input   (dell_smm)
 *
 * All temp files report millidegrees Celsius; divide by 1000 for degrees C.
 * A value of -1.0 indicates the file was unavailable or unreadable.
 * A fan_rpm of -1 indicates the file was unavailable or unreadable.
 */
#define SYSMON_NUM_CORES 2

typedef struct {
    double  package_temp_c;
    double  core_temp_c[SYSMON_NUM_CORES];
    int32_t fan_rpm;
} ThermalInfo;

int  read_thermal_info(ThermalInfo *t);
void print_thermal(const ThermalInfo *t);

/* — Shared helpers —————————————————————————————— */
void print_bar(const char *label, double pct, int width);

#endif /* SYSMON_H */
