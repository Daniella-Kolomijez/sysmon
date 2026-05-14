#include <stdio.h>
#include <string.h>
#include "sysmon.h"

/* Reads the first non-loopback interface from /proc/net/dev */
int read_net_stats(NetStats *n) {
    FILE *f = fopen("/proc/net/dev", "r");
    if (!f) return -1;

    char line[256];
    /* Skip two header lines */
    if (!fgets(line, sizeof(line), f) || !fgets(line, sizeof(line), f)) {
        fclose(f);
        return -1;
    }

    while (fgets(line, sizeof(line), f)) {
        char iface[32];
        uint64_t rx_bytes, rx_packets, rx_errs, rx_drop,
                 rx_fifo, rx_frame, rx_comp, rx_multi,
                 tx_bytes, tx_packets, tx_errs, tx_drop,
                 tx_fifo, tx_colls, tx_carr, tx_comp;

        if (sscanf(line,
            " %31[^:]: %lu %lu %lu %lu %lu %lu %lu %lu "
                        "%lu %lu %lu %lu %lu %lu %lu %lu",
            iface,
            &rx_bytes, &rx_packets, &rx_errs, &rx_drop,
            &rx_fifo,  &rx_frame,   &rx_comp, &rx_multi,
            &tx_bytes, &tx_packets, &tx_errs, &tx_drop,
            &tx_fifo,  &tx_colls,   &tx_carr, &tx_comp) == 17) {

            if (strcmp(iface, "lo") == 0) continue;  /* skip loopback */

            snprintf(n->iface, sizeof(n->iface), "%s", iface);
            n->rx_bytes   = rx_bytes;
            n->tx_bytes   = tx_bytes;
            n->rx_packets = rx_packets;
            n->tx_packets = tx_packets;
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return -1;
}

static const char *human_rate(double bytes_per_sec, char *buf, int bufsz) {
    if (bytes_per_sec >= 1024.0 * 1024.0)
        snprintf(buf, bufsz, "%.2f MB/s", bytes_per_sec / (1024.0 * 1024.0));
    else if (bytes_per_sec >= 1024.0)
        snprintf(buf, bufsz, "%.1f KB/s", bytes_per_sec / 1024.0);
    else
        snprintf(buf, bufsz, "%.0f B/s",  bytes_per_sec);
    return buf;
}

void print_net(const NetStats *prev, const NetStats *curr, int interval_sec) {
    double rx_rate = (double)(curr->rx_bytes - prev->rx_bytes) / interval_sec;
    double tx_rate = (double)(curr->tx_bytes - prev->tx_bytes) / interval_sec;

    char rx_buf[32], tx_buf[32];
    human_rate(rx_rate, rx_buf, sizeof(rx_buf));
    human_rate(tx_rate, tx_buf, sizeof(tx_buf));

    printf("\033[1;33m▶ NETWORK  (%s)\033[0m\n", curr->iface);
    printf("   ↓ RX : %-12s  (%lu packets total)\n", rx_buf, curr->rx_packets);
    printf("   ↑ TX : %-12s  (%lu packets total)\n", tx_buf, curr->tx_packets);
    printf("\n");
}
