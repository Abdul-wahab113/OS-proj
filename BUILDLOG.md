
## Scheduler Modification Error

Error:
sed: unknown option to 's'

Cause:
The forward slash in the replacement expression
conflicted with the default sed delimiter.

Solution:
Used the pipe character as an alternative delimiter.

Command:
sed -i 's|(100 \* HZ / 1000)|(200 * HZ / 1000)|' include/linux/sched/rt.h

## Custom System Call Compilation Error

Error:
No rule to make target 'kernel/cloudos.o'.

Cause:
The custom system call source file and its build
registration had not yet been created.

Resolution attempted:
Created kernel/cloudos.c, registered cloudos.o in
kernel/Makefile, added system call declarations,
and registered syscall numbers 454 and 455.


## Successful Kernel Compilation and Boot

The Linux 6.6.30 kernel was successfully customized,
compiled, installed and booted in VMware.

Build command:
make -j4

Installation commands:
sudo make modules_install
sudo make install
sudo update-grub
sudo reboot

Verified runtime results:
- Kernel version: 6.6.30-G3-cloudos
- CloudOS boot banner displayed successfully.
- All three member names and roll numbers displayed.
- SCHED_RR time slice: 200 ms.

All initial kernel runtime verification tests passed.

## Process Scheduler Module

Created the schedinfo kernel module and compiled it
against the customized CloudOS kernel.

The module was loaded successfully and created:

/proc/schedinfo_g3

Verified process IDs, names, nice values, scheduling
policies, voluntary and involuntary context switches.

The customized Round Robin time slice of 200 ms
was verified on the running kernel.

Created schedtest.c to compare CPU shares under
normal and Round Robin scheduling policies.

## Memory Management Module

Created and compiled memstat.ko against Linux
6.6.30-G3-cloudos.

Successfully loaded the module using insmod.

Verified /proc/memstat_g3, PID selection, total
and free RAM, virtual memory, resident pages,
memory areas and page fault counters.

The memtest program allocated and touched memory
in four steps of 32 MB.

The 88 MB resident-memory threshold was exceeded
at the 96 MB and 128 MB allocation steps.

Verified kernel warning messages through dmesg.

Memory usage returned to normal after munmap.

Bonus functionality verified:
- Virtual memory address ranges.
- Memory area permissions.
- Runtime threshold modification from 88 to 120 MB.

Restored the required threshold of 88 MB.


## Character Device Driver

Created group_dev.c and the shared group_ioctl.h header.

Successfully compiled group_dev.ko against the
customized Linux 6.6.30-G3-cloudos kernel.

Successfully loaded the module using insmod.

Created character device /dev/group3 with a
4096-byte internal buffer.

Implemented:
- Open and release operations.
- Read and write operations.
- Mutex-protected shared buffer.
- IOCTL for clearing the buffer.
- IOCTL for retrieving buffered byte count.
- Blocking reads using kernel wait queues.
- Non-blocking reads with EAGAIN.
- Driver statistics through /proc/group3_stats.

All seven device tests passed.

Concurrent writing test:
- Two independent processes.
- 20 messages written by each process.
- 40 expected messages.
- 40 received messages.
- 880 bytes buffered.
- No missing or corrupted messages.
- Final buffer state: 0 bytes.

Driver statistics were successfully verified.

## VMware Network Connectivity Issue

Problem:
GitHub push failed because the virtual machine
had no network connectivity.

Diagnosis:
- Ethernet interface ens33 had NO-CARRIER.
- No IP address or default gateway was assigned.
- The Intel E1000 kernel driver was correctly loaded.
- VMware networking services were not running.

Solution:
- Started VMware networking services on Windows.
- Restarted NetworkManager inside Ubuntu.
- Reconnected the ens33 network interface.

Verified results:
- Ethernet carrier: 1
- DHCP address assigned successfully.
- Internet connectivity restored.
- Zero packet loss during connectivity testing.
- GitHub domain resolution successful.
- Project successfully pushed to GitHub.

No kernel recompilation was required.
