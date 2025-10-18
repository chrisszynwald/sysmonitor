# Sysmonitor

A lightweight Linux system resource monitor written in C.

## Core Functionality

- Reads `/proc/stat` and compares `idle + iowait` time delta to total time delta to compute CPU usage.
- Reads `/proc/meminfo` for memory usage.
- Loops over `/proc/` and scans PID directories for running process states.

## Installation

### Requirements
- gcc  
- make  

### Steps
1. Clone the repository  
   ```bash
   git clone https://github.com/chrisszynwald/sysmonitor.git
2. cd sysmonitor
3. make
4. ./sysmonitor [--interval <seconds>] [--log]
