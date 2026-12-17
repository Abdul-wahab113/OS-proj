# CloudOS

A customized Linux operating system developed as an
Operating Systems Lab final semester project.

CloudOS extends the Linux 6.6.30 kernel with custom system
calls, process scheduling, memory monitoring, and a
synchronized character device driver.

## Academic Information

- University: University of Sargodha
- Instructor: Mustabshera Fatima
- Course: Operating Systems Lab
- Project: Final Semester Project
- CLO: CLO-2
- Group: 3

## Group Members

| Name | Roll Number | Proposed Responsibility |
|---|---|---|
| Abdul Wahab | 242828 | Kernel customization and system calls |
| Ammar | 243347 | Process scheduling |
| Haseeb | 242798 | Memory management and device I/O |

## System Configuration

| Parameter | Value |
|---|---|
| Operating system | CloudOS |
| Base kernel | Linux 6.6.30 |
| Kernel release | 6.6.30-G3-cloudos |
| Architecture | x86_64 |
| Development platform | Ubuntu 22.04 LTS |
| Virtualization | VMware |
| CPU cores | 4 |
| RAM | 8 GB |
| Virtual disk | 60 GB |
| RR time slice | 200 ms |
| Memory threshold | 88 MB |
| Device buffer | 4096 bytes |

## Implemented Features

### 1. Kernel Customization and System Calls

- Custom kernel version suffix.
- Custom boot banner with group identity.
- Successful compilation and boot of the modified kernel.
- System call 454: cloudos_procinfo.
- System call 455: cloudos_groupinfo.
- Safe kernel-to-user data transfer using copy_to_user.
- Argument validation using EINVAL and EFAULT.

### 2. Process Scheduling

- Customized SCHED_RR time slice of 200 ms.
- Loadable scheduler monitoring module.
- Process monitoring through /proc/schedinfo_g3.
- Process ID, name, nice value and scheduling policy.
- Voluntary and involuntary context switch counters.
- Scheduling policy and nice-value filtering.
- CPU share comparison using CPU-bound processes.

### 3. Memory Management

- Loadable memory monitoring module.
- Memory statistics through /proc/memstat_g3.
- Total and free RAM.
- Process selection through PID.
- Virtual memory and resident memory.
- Virtual memory area count.
- Minor and major page faults.
- Kernel warnings when inspected RSS exceeds 88 MB.
- Virtual memory ranges and permissions.
- Runtime-configurable memory threshold.

### 4. Character Device Driver

- Character device: /dev/group3.
- Internal buffer capacity: 4096 bytes.
- Open, release, read and write operations.
- Mutex-protected shared buffer.
- IOCTL commands for buffer clearing and byte counting.
- Blocking reads using kernel wait queues.
- Non-blocking reads using EAGAIN.
- Driver statistics through /proc/group3_stats.
- Concurrent process writing without data corruption.

## Repository Structure

    CloudOS/
    |-- kernel-changes/
    |-- modules/
    |   |-- scheduler/
    |   |-- memory/
    |   `-- device/
    |-- tests/
    |-- patches/
    |-- screenshots/
    |-- docs/
    |-- scripts/
    |-- README.md
    |-- BUILDLOG.md
    `-- test_log.txt

## Kernel Build Instructions

Download Linux 6.6.30 from kernel.org and extract it.

Apply the group patch from the kernel source directory:

    patch -p1 < /path/to/group3.patch

Copy the supplied final .config into the kernel directory.

Build and install:

    make olddefconfig
    make -j4
    sudo make modules_install
    sudo make install
    sudo update-grub
    sudo reboot

Verify:

    uname -r
    sudo dmesg | grep -A 6 "Welcome to CloudOS"
    cat /proc/sys/kernel/sched_rr_timeslice_ms

## Module Compilation

Each module directory contains a Makefile.

Set KDIR to the completed CloudOS kernel build tree
if it differs from the default path.

    make KDIR=/path/to/linux-6.6.30

## Module Loading

    sudo insmod modules/scheduler/schedinfo.ko
    sudo insmod modules/memory/memstat.ko
    sudo insmod modules/device/group_dev.ko

## Testing

Compile the user-space test programs:

    gcc -Wall -Wextra -O2 tests/syscalltest.c -o tests/syscalltest
    gcc -Wall -Wextra -O2 tests/schedtest.c -o tests/schedtest
    gcc -Wall -Wextra -O2 tests/memtest.c -o tests/memtest
    gcc -Wall -Wextra -O2 tests/devtest.c -o tests/devtest

Run the tests on the customized CloudOS kernel:

    ./tests/syscalltest
    sudo ./tests/schedtest
    sudo ./tests/memtest
    sudo ./tests/devtest

## Verified Results

- Custom kernel successfully booted.
- All four system call tests passed.
- Scheduler interval verified as 200 ms.
- Equal-priority RR processes received similar CPU shares.
- Memory warnings generated at 96 MB and 128 MB allocations.
- Memory usage returned to normal after deallocation.
- All seven device driver tests passed.
- Two concurrent writers produced 40 intact messages.
- Blocking reader successfully awakened after a write.
- Kernel patch passed dry-run validation.

Actual runtime results are available in test_log.txt.

## Known Limitations

- Memory threshold checks occur when process statistics
  are inspected rather than through continuous monitoring.
- The third optional PID-based system call is not implemented.
- The scheduler before-and-after bonus comparison has not
  been completed.

## AI Assistance

ChatGPT was used for understanding project requirements,
implementation guidance, code generation, debugging,
testing guidance and documentation preparation.

All reported runtime outputs were obtained from the actual
CloudOS virtual machine.

Each member must understand, review and be able to explain
and modify their respective implementation during the viva.

## License

The modified Linux kernel and kernel modules follow
the applicable GPL-2.0 licensing requirements.
