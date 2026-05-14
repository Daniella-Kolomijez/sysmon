#include <stdio.h>
#include <string.h>
#include "sysmon.h"

/* Reads stats for the first non-loop, non-ram block device from /proc/diskstats */
int read_disk_stats(DiskStats *d) {
    FILE *f = fopen("/proc/diskstats", "r");
    if (!f) return -1;

    unsigned int major, minor;
    char dev[32];
    uint64_t rd, rd_merged, rd_sectors, rd_ms,
             wr, wr_merged, wr_sectors, wr_ms,
             io_in_prog, io_ms, weighted_io_ms;

    while (fscanf(f, "%u %u %31s %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
                  &major, &minor, dev,
                  &rd, &rd_merged, &rd_sectors, &rd_ms,
                  &wr, &wr_merged, &wr_sectors, &wr_ms,
                  &io_in_prog, &io_ms, &weighted_io_ms) == 14) {

        /* Skip loop and ram devices */
        if (strncmp(dev, "loop", 4) == 0 || strncmp(dev, "ram", 3) == 0)
            continue;
        /* Skip partitions (sda1, nvme0n1p1, etc.) — keep base devices */
        int len = strlen(dev);
        if (len > 0 && dev[len-1] >= '0' && dev[len-1] <= '9') {
            /* nvme devices end in numbers legitimately (nvme0n1), allow them */
            if (strncmp(dev, "nvme", 4) != 0) continue;
        }

        strncpy(d->device, dev, sizeof(d->device) - 1);
        d->reads_completed  = rd;
        d->writes_completed = wr;
        d->read_sectors     = rd_sectors;
        d->write_sectors    = wr_sectors;
        fclose(f);
        return 0;
    }

    fclose(f);
    return -1;
}

void print_disk(const DiskStats *d) {
    /* Sectors are 512 bytes on Linux */
    double read_mb  = (double)d->read_sectors  * 512.0 / (1024.0 * 1024.0);
    double write_mb = (double)d->write_sectors * 512.0 / (1024.0 * 1024.0);

    printf("\033[1;33m▶ DISK  (%s)\033[0m\n", d->device);
    printf("   Reads  completed : %lu   (%.1f MB total)\n",
           d->reads_completed, read_mb);
    printf("   Writes completed : %lu   (%.1f MB total)\n",
           d->writes_completed, write_mb);
    printf("\n");
}
