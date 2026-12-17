#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <sys/utsname.h>

#define SYS_CLOUDOS_PROCINFO 454
#define SYS_CLOUDOS_GROUPINFO 455

struct cloudos_process_info {
    int32_t pid;
    int32_t ppid;
    int32_t priority;
    int32_t nice;
    int32_t policy;
    char name[16];
};

struct cloudos_group_info {
    uint32_t group_number;
    uint32_t rr_timeslice_ms;
    uint32_t memory_threshold_mb;
    uint32_t device_buffer_bytes;
};

int main(void)
{
    struct cloudos_process_info process = {0};
    struct cloudos_group_info group = {0};
    struct utsname system;

    if (uname(&system) != 0 ||
        strcmp(system.release, "6.6.30-G3-cloudos") != 0) {
        fprintf(stderr, "Error: CloudOS kernel required.\n");
        return 1;
    }

    printf("========================================\n");
    printf("       CloudOS System Call Test\n");
    printf("========================================\n");

    printf("\n[TEST 1] Process Information\n");

    if (syscall(SYS_CLOUDOS_PROCINFO, &process) == -1) {
        perror("cloudos_procinfo");
        return 1;
    }

    printf("PID:               %d\n", process.pid);
    printf("Parent PID:        %d\n", process.ppid);
    printf("Process Name:      %s\n", process.name);
    printf("Priority:          %d\n", process.priority);
    printf("Nice Value:        %d\n", process.nice);
    printf("Scheduling Policy: %d\n", process.policy);

    if (process.pid != getpid() ||
        process.ppid != getppid()) {
        printf("Result: FAILED\n");
        return 1;
    }

    printf("Result: PASSED\n");

    printf("\n[TEST 2] Group Information\n");

    if (syscall(SYS_CLOUDOS_GROUPINFO, &group) == -1) {
        perror("cloudos_groupinfo");
        return 1;
    }

    printf("Group Number:      %u\n", group.group_number);
    printf("RR Time Slice:     %u ms\n", group.rr_timeslice_ms);
    printf("Memory Threshold:  %u MB\n", group.memory_threshold_mb);
    printf("Device Buffer:     %u bytes\n", group.device_buffer_bytes);

    if (group.group_number != 3 ||
        group.rr_timeslice_ms != 200 ||
        group.memory_threshold_mb != 88 ||
        group.device_buffer_bytes != 4096) {
        printf("Result: FAILED\n");
        return 1;
    }

    printf("Result: PASSED\n");

    printf("\n[TEST 3] NULL Pointer Validation\n");

    errno = 0;

    if (syscall(SYS_CLOUDOS_PROCINFO, NULL) == -1 &&
        errno == EINVAL) {
        printf("Error correctly returned: EINVAL\n");
        printf("Result: PASSED\n");
    } else {
        printf("Result: FAILED\n");
        return 1;
    }

    printf("\n[TEST 4] Invalid Address Validation\n");

    errno = 0;

    if (syscall(SYS_CLOUDOS_GROUPINFO,
                (void *)(uintptr_t)1) == -1 &&
        errno == EFAULT) {
        printf("Error correctly returned: EFAULT\n");
        printf("Result: PASSED\n");
    } else {
        printf("Result: FAILED\n");
        return 1;
    }

    printf("\n========================================\n");
    printf("       ALL 4 TESTS PASSED\n");
    printf("========================================\n");

    return 0;
}
