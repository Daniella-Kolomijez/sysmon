#include <stdio.h>
#include <string.h>
#include "sysmon.h"

int read_mem_info(MemInfo *m) {
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return -1;

    char key[64];
    uint64_t val;
    char unit[8];
    int fields = 0;

    while (fscanf(f, "%63s %lu %7s", key, &val, unit) == 3 && fields < 5) {
        if      (strcmp(key, "MemTotal:")     == 0) { m->total_kb     = val; fields++; }
        else if (strcmp(key, "MemFree:")      == 0) { m->free_kb      = val; fields++; }
        else if (strcmp(key, "MemAvailable:") == 0) { m->available_kb = val; fields++; }
        else if (strcmp(key, "Buffers:")      == 0) { m->buffers_kb   = val; fields++; }
        else if (strcmp(key, "Cached:")       == 0) { m->cached_kb    = val; fields++; }
    }
    fclose(f);
    return 0;
}

static double kb_to_mb(uint64_t kb) { return kb / 1024.0; }
static double kb_to_gb(uint64_t kb) { return kb / 1048576.0; }

void print_mem(const MemInfo *m) {
    uint64_t used_kb = m->total_kb - m->available_kb;
    double   pct     = 100.0 * (double)used_kb / (double)m->total_kb;

    printf("\033[1;33m▶ MEMORY\033[0m\n");
    print_bar("Used", pct, 40);
    printf("   Total     : %.1f GB\n", kb_to_gb(m->total_kb));
    printf("   Used      : %.1f MB  (%.1f%%)\n", kb_to_mb(used_kb), pct);
    printf("   Available : %.1f MB\n", kb_to_mb(m->available_kb));
    printf("   Buffers   : %.1f MB\n", kb_to_mb(m->buffers_kb));
    printf("   Cached    : %.1f MB\n", kb_to_mb(m->cached_kb));
    printf("\n");
}
