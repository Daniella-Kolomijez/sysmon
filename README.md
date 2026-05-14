# sysmon

A lightweight Linux system monitor written in C.

Reads directly from the Linux kernel's virtual filesystems (`/proc`, `/sys`) with no external dependencies — the same approach used in embedded Linux and industrial monitoring systems.

## Features

- **CPU** — usage percentage (calculated from `/proc/stat`) and temperature (via hwmon or thermal zones)
- **Memory** — total, used, available, buffers, and cache from `/proc/meminfo`
- **Disk** — read/write activity from `/proc/diskstats`
- **Network** — live RX/TX throughput and packet counts from `/proc/net/dev`
- Color-coded progress bars (green / yellow / red thresholds)
- Refreshes every 2 seconds with a clean terminal display

## Build

```bash
git clone https://github.com/yourusername/sysmon.git
cd sysmon
make
./sysmon
```

Requires: `gcc`, `make`. No third-party libraries needed.

## Why This Project

Built as a practical exercise in systems programming and embedded Linux concepts — reading hardware state directly from kernel interfaces, managing polling intervals, and presenting real-time data efficiently in C.

The same `/proc` and `/sys` interfaces used here are standard on embedded Linux targets (Raspberry Pi, Yocto, Buildroot systems) and in industrial monitoring applications.

## Project Structure

```
sysmon/
├── main.c      — entry point, signal handling, main loop
├── cpu.c       — CPU usage and temperature
├── mem.c       — memory stats
├── disk.c      — disk I/O stats
├── net.c       — network throughput
├── util.c      — shared helpers (progress bar)
├── sysmon.h    — structs and function declarations
└── Makefile
```

## Ideas for Extension

- Log data to CSV file for graphing
- Add per-core CPU breakdown
- Alert thresholds with sound/notification
- MQTT publish for IoT dashboard integration
- Port to bare-metal ARM with a simulated `/proc`-style interface
```
