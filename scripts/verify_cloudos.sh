#!/bin/bash

echo "========================================"
echo "       CloudOS System Verification"
echo "========================================"

echo
echo "Kernel Version:"
uname -r

echo
echo "Boot Banner:"
sudo dmesg | grep -B 1 -A 6 "Welcome to CloudOS"

echo
echo "Round Robin Time Slice:"
cat /proc/sys/kernel/sched_rr_timeslice_ms

echo
echo "Loaded Modules:"
lsmod | grep -E 'schedinfo|memstat|group_dev'

echo
echo "Custom Interfaces:"
ls -l /proc/schedinfo_g3
ls -l /proc/memstat_g3
ls -l /proc/group3_stats
ls -l /dev/group3

echo
echo "Device Statistics:"
cat /proc/group3_stats
