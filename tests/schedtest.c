#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <stdint.h>

#define WORKERS 3
#define DURATION 5

static double seconds(clockid_t clock_id)
{
    struct timespec ts;

    if (clock_gettime(clock_id, &ts) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void worker(int policy, int value,
                   int cpu, double start)
{
    cpu_set_t cpuset;
    struct sched_param param = {0};
    struct timespec interval;
    volatile uint64_t counter = 0;

    CPU_ZERO(&cpuset);
    CPU_SET(cpu, &cpuset);

    if (sched_setaffinity(0, sizeof(cpuset), &cpuset)) {
        perror("sched_setaffinity");
        _exit(1);
    }

    if (policy == SCHED_OTHER) {
        if (setpriority(PRIO_PROCESS, 0, value)) {
            perror("setpriority");
            _exit(1);
        }
    } else {
        param.sched_priority = value;

        if (sched_setscheduler(0, SCHED_RR, &param)) {
            perror("sched_setscheduler");
            _exit(1);
        }

        if (sched_rr_get_interval(0, &interval) == 0) {
            printf("PID %d: RR interval = %.2f ms\n",
                   getpid(),
                   interval.tv_sec * 1000.0 +
                   interval.tv_nsec / 1e6);
        }
    }

    while (seconds(CLOCK_MONOTONIC) < start)
        usleep(1000);

    double cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);

    while (seconds(CLOCK_MONOTONIC) < start + DURATION) {
        for (int i = 0; i < 100000; i++)
            counter++;
    }

    double used =
        seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start;

    printf("%-8d %-10s %-8d %-12.3f %.2f%%\n",
           getpid(),
           policy == SCHED_OTHER ? "NORMAL" : "RR",
           value,
           used,
           used / DURATION * 100.0);

    fflush(stdout);
    _exit(0);
}

static int run_test(int policy, int values[], int cpu)
{
    pid_t children[WORKERS];
    int created = 0;
    int failed = 0;

    double start = seconds(CLOCK_MONOTONIC) + 1.0;

    printf("%-8s %-10s %-8s %-12s %s\n",
           "PID", "POLICY", "VALUE", "CPU TIME", "CPU SHARE");

    fflush(stdout);

    for (int i = 0; i < WORKERS; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            failed = 1;
            break;
        }

        if (pid == 0)
            worker(policy, values[i], cpu, start);

        children[created++] = pid;
    }

    for (int i = 0; i < created; i++) {
        int status;

        if (waitpid(children[i], &status, 0) < 0 ||
            !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0)
            failed = 1;
    }

    return failed;
}

int main(void)
{
    int nice_values[] = {0, 5, 10};
    int rr_priorities[] = {10, 20, 30};
    int rr_equal[] = {20, 20, 20};

    cpu_set_t allowed;
    int cpu = -1;
    int failed = 0;

    setvbuf(stdout, NULL, _IOLBF, 0);

    if (sched_getaffinity(0, sizeof(allowed), &allowed)) {
        perror("sched_getaffinity");
        return 1;
    }

    for (int i = 0; i < CPU_SETSIZE; i++) {
        if (CPU_ISSET(i, &allowed)) {
            cpu = i;
            break;
        }
    }

    if (cpu < 0)
        return 1;

    printf("========================================\n");
    printf("    CloudOS Group 3 - Scheduler Test\n");
    printf("========================================\n");

    printf("All workers assigned to CPU %d\n", cpu);

    printf("\n[TEST 1] Different Nice Values\n");
    failed |= run_test(SCHED_OTHER, nice_values, cpu);

    printf("\n[TEST 2] Different RR Priorities\n");
    failed |= run_test(SCHED_RR, rr_priorities, cpu);

    printf("\n[TEST 3] Equal RR Priorities\n");
    failed |= run_test(SCHED_RR, rr_equal, cpu);

    printf("\n========================================\n");
    printf("%s\n", failed ?
           "SCHEDULER TESTS ENCOUNTERED ERRORS" :
           "SCHEDULER TESTS COMPLETED");
    printf("========================================\n");

    return failed;
}
