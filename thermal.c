#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <dirent.h>
#include "sysmon.h"

#define HWMON_BASE      "/sys/class/hwmon"
#define HWMON_MAX       16      /* scan hwmon0 through hwmon15 */
#define NAME_BUF        32
#define PATH_BUF        128

/* ------------------------------------------------------------------ */
/* Internal helper: read a single integer from a sysfs file.           */
/* Returns 1 on success, 0 on failure.                                 */
/* ------------------------------------------------------------------ */
static int read_sysfs_int(const char *path, int64_t *out)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return 0;
    }

    int ok = (fscanf(f, "%lld", (long long *)out) == 1);
    fclose(f);
    return ok;
}

/* ------------------------------------------------------------------ */
/* Internal helper: read the name of a hwmon device.                   */
/* Returns 1 on success, 0 on failure.                                 */
/* ------------------------------------------------------------------ */
static int read_hwmon_name(int index, char *name_out)
{
    char path[PATH_BUF];
    snprintf(path, sizeof(path), "%s/hwmon%d/name", HWMON_BASE, index);

    FILE *f = fopen(path, "r");
    if (!f) {
        return 0;
    }

    int ok = (fscanf(f, "%31s", name_out) == 1);
    fclose(f);
    return ok;
}

/* ------------------------------------------------------------------ */
/* Internal helper: find hwmon index by device name.                   */
/* Returns index on success, -1 if not found.                          */
/* ------------------------------------------------------------------ */
static int find_hwmon(const char *target_name)
{
    char name[NAME_BUF];

    for (int i = 0; i < HWMON_MAX; i++) {
        if (read_hwmon_name(i, name)) {
            if (strncmp(name, target_name, NAME_BUF) == 0) {
                return i;
            }
        }
    }

    return -1;
}

/* ------------------------------------------------------------------ */
/* read_thermal_info                                                    */
/*                                                                      */
/* Discovers hwmon devices by name at runtime — robust across reboots  */
/* where kernel may assign different hwmon index numbers.               */
/*                                                                      */
/* Populates t with current thermal and fan data.                       */
/* Unavailable fields are set to -1.0 (temps) or -1 (fan_rpm).         */
/* Returns 0 if all reads succeeded, -1 if any field was unavailable.  */
/* ------------------------------------------------------------------ */
int read_thermal_info(ThermalInfo *t)
{
    int ok = 1;
    int64_t raw = 0;
    char path[PATH_BUF];

    /* Discover coretemp device */
    int coretemp_idx = find_hwmon("coretemp");

    if (coretemp_idx >= 0) {
        /* Package temperature — temp1_input */
        snprintf(path, sizeof(path),
                 "%s/hwmon%d/temp1_input", HWMON_BASE, coretemp_idx);
        if (read_sysfs_int(path, &raw)) {
            t->package_temp_c = (double)raw / 1000.0;
        } else {
            t->package_temp_c = -1.0;
            ok = 0;
        }

        /* Core 0 — temp2_input */
        snprintf(path, sizeof(path),
                 "%s/hwmon%d/temp2_input", HWMON_BASE, coretemp_idx);
        if (read_sysfs_int(path, &raw)) {
            t->core_temp_c[0] = (double)raw / 1000.0;
        } else {
            t->core_temp_c[0] = -1.0;
            ok = 0;
        }

        /* Core 1 — temp3_input */
        snprintf(path, sizeof(path),
                 "%s/hwmon%d/temp3_input", HWMON_BASE, coretemp_idx);
        if (read_sysfs_int(path, &raw)) {
            t->core_temp_c[1] = (double)raw / 1000.0;
        } else {
            t->core_temp_c[1] = -1.0;
            ok = 0;
        }
    } else {
        t->package_temp_c = -1.0;
        t->core_temp_c[0] = -1.0;
        t->core_temp_c[1] = -1.0;
        ok = 0;
    }

    /* Discover dell_smm device for fan speed */
    int dellsmm_idx = find_hwmon("dell_smm");

    if (dellsmm_idx >= 0) {
        snprintf(path, sizeof(path),
                 "%s/hwmon%d/fan1_input", HWMON_BASE, dellsmm_idx);
        if (read_sysfs_int(path, &raw)) {
            t->fan_rpm = (int32_t)raw;
        } else {
            t->fan_rpm = -1;
            ok = 0;
        }
    } else {
        t->fan_rpm = -1;
        ok = 0;
    }

    return ok ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* print_thermal                                                         */
/*                                                                      */
/* Prints thermal and fan info to stdout in a style consistent with     */
/* the rest of sysmon's output.                                         */
/* ------------------------------------------------------------------ */
void print_thermal(const ThermalInfo *t)
{
    printf("\033[1;33m▶ Thermal:\033[0m\n");

    if (t->package_temp_c >= 0.0) {
        printf("  Package:  %6.1f C\n", t->package_temp_c);
    } else {
        printf("  Package:  unavailable\n");
    }

    if (t->core_temp_c[0] >= 0.0) {
        printf("  Core 0:   %6.1f C\n", t->core_temp_c[0]);
    } else {
        printf("  Core 0:   unavailable\n");
    }

    if (t->core_temp_c[1] >= 0.0) {
        printf("  Core 1:   %6.1f C\n", t->core_temp_c[1]);
    } else {
        printf("  Core 1:   unavailable\n");
    }

    if (t->fan_rpm >= 0) {
        printf("  Fan:      %5d RPM\n", t->fan_rpm);
    } else {
        printf("  Fan:      unavailable\n");
    }
}
