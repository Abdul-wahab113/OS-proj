#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>

#define PROC_PATH "/proc/memstat_g3"
#define MB (1024UL * 1024UL)
#define STEPS 4
#define STEP_SIZE (32 * MB)

static int show_memory(void)
{
    FILE *fp;
    char buffer[512];

    fp = fopen(PROC_PATH, "r");

    if (!fp) {
        perror("Opening memory statistics");
        return -1;
    }

    while (fgets(buffer, sizeof(buffer), fp))
        fputs(buffer, stdout);

    fclose(fp);
    return 0;
}

int main(void)
{
    volatile unsigned char *blocks[STEPS];
    FILE *fp;
    long page_size = sysconf(_SC_PAGESIZE);

    if (page_size <= 0)
        return 1;

    printf("========================================\n");
    printf("      CloudOS Memory Management Test\n");
    printf("========================================\n");

    printf("Test process PID: %d\n", getpid());
    printf("Allocation step: 32 MB\n");
    printf("Group threshold: 88 MB\n");

    fp = fopen(PROC_PATH, "w");

    if (!fp) {
        perror("Opening proc interface");
        return 1;
    }

    fprintf(fp, "%d\n", getpid());

    if (fclose(fp) == EOF) {
        perror("Selecting PID");
        return 1;
    }

    printf("\n===== BASELINE =====\n");

    if (show_memory() != 0)
        return 1;

    for (int i = 0; i < STEPS; i++) {
        blocks[i] = mmap(NULL,
                         STEP_SIZE,
                         PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS,
                         -1, 0);

        if (blocks[i] == MAP_FAILED) {
            perror("mmap");
            return 1;
        }

        for (size_t j = 0; j < STEP_SIZE;
             j += (size_t)page_size) {
            blocks[i][j] = 1;
        }

        printf("\n========================================\n");
        printf("STEP %d: %lu MB allocated and touched\n",
               i + 1,
               (i + 1) * STEP_SIZE / MB);
        printf("========================================\n");

        if (show_memory() != 0)
            return 1;

        sleep(1);
    }

    for (int i = 0; i < STEPS; i++)
        munmap((void *)blocks[i], STEP_SIZE);

    printf("\n===== AFTER MEMORY RELEASE =====\n");

    if (show_memory() != 0)
        return 1;

    printf("\nMEMORY TEST COMPLETED\n");

    return 0;
}
