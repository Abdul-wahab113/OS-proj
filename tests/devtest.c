#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <poll.h>

#include "../modules/device/group_ioctl.h"

#define DEVICE_PATH "/dev/group3"
#define WRITES_PER_PROCESS 20

static int get_count(int fd, uint32_t *count)
{
    if (ioctl(fd, GROUP_GET_COUNT, count) < 0) {
        perror("GROUP_GET_COUNT");
        return -1;
    }

    return 0;
}

static void writer(int id, int gate)
{
    int fd;
    char message[64];
    char signal;

    if (read(gate, &signal, 1) != 1)
        _exit(1);

    close(gate);

    fd = open(DEVICE_PATH, O_WRONLY);

    if (fd < 0) {
        perror("Child open");
        _exit(1);
    }

    for (int i = 0; i < WRITES_PER_PROCESS; i++) {

        int length = snprintf(
            message, sizeof(message),
            "Process %d: Message %02d\n", id, i);

        if (write(fd, message, length) != length) {
            perror("Child write");
            close(fd);
            _exit(1);
        }

        usleep(1000);
    }

    close(fd);
    _exit(0);
}

int main(void)
{
    int fd;
    uint32_t count;
    char buffer[GROUP_BUFFER_SIZE + 1];
    const char *message = "Hello CloudOS!";
    ssize_t bytes;
    pid_t p1, p2;
    int s1, s2;
    int gate[2];

    setvbuf(stdout, NULL, _IONBF, 0);

    printf("========================================\n");
    printf("     CloudOS Device Driver Test\n");
    printf("========================================\n");

    fd = open(DEVICE_PATH, O_RDWR | O_NONBLOCK);

    if (fd < 0) {
        perror("open");
        return 1;
    }

    printf("\n[TEST 1] Device Open\n");
    printf("PASSED\n");

    printf("\n[TEST 2] Clear Buffer IOCTL\n");

    if (ioctl(fd, GROUP_CLEAR_BUFFER) < 0)
        goto failed;

    if (get_count(fd, &count) || count != 0)
        goto failed;

    printf("Buffered bytes: %u\n", count);
    printf("PASSED\n");

    printf("\n[TEST 3] Write Operation\n");

    if (write(fd, message, strlen(message))
        != (ssize_t)strlen(message))
        goto failed;

    printf("Written: %s\n", message);

    if (get_count(fd, &count) ||
        count != strlen(message))
        goto failed;

    printf("Buffered bytes: %u\n", count);
    printf("PASSED\n");

    printf("\n[TEST 4] Read Operation\n");

    bytes = read(fd, buffer, sizeof(buffer) - 1);

    if (bytes < 0)
        goto failed;

    buffer[bytes] = '\0';

    printf("Received: %s\n", buffer);

    if (strcmp(buffer, message) != 0)
        goto failed;

    printf("PASSED\n");

    printf("\n[TEST 5] Empty Buffer Validation\n");

    errno = 0;

    if (read(fd, buffer, 1) != -1 ||
        errno != EAGAIN)
        goto failed;

    printf("EAGAIN returned correctly\n");
    printf("PASSED\n");

    printf("\n[TEST 6] Concurrent Process Writing\n");

    if (ioctl(fd, GROUP_CLEAR_BUFFER) < 0)
        goto failed;

    if (pipe(gate) < 0)
        goto failed;

    p1 = fork();

    if (p1 == 0) {
        close(gate[1]);
        writer(1, gate[0]);
    }

    if (p1 < 0) {
        close(gate[0]);
        close(gate[1]);
        goto failed;
    }

    p2 = fork();

    if (p2 == 0) {
        close(gate[1]);
        writer(2, gate[0]);
    }

    if (p2 < 0) {
        close(gate[0]);
        close(gate[1]);
        waitpid(p1, &s1, 0);
        goto failed;
    }

    close(gate[0]);

    if (write(gate[1], "XX", 2) != 2) {
        close(gate[1]);
        waitpid(p1, &s1, 0);
        waitpid(p2, &s2, 0);
        goto failed;
    }

    close(gate[1]);

    if (waitpid(p1, &s1, 0) < 0 ||
        waitpid(p2, &s2, 0) < 0)
        goto failed;

    if (!WIFEXITED(s1) || WEXITSTATUS(s1) ||
        !WIFEXITED(s2) || WEXITSTATUS(s2))
        goto failed;

    if (get_count(fd, &count))
        goto failed;

    printf("Concurrent buffered bytes: %u\n", count);

    bytes = read(fd, buffer, sizeof(buffer) - 1);

    if (bytes <= 0)
        goto failed;

    buffer[bytes] = '\0';

    printf("\nCombined buffer contents:\n%s", buffer);

    int seen[2][WRITES_PER_PROCESS] = {0};
    int lines = 0;
    char *line = strtok(buffer, "\n");

    while (line) {
        int process_id, message_id;
        int consumed = 0;

        if (sscanf(line, "Process %d: Message %d%n",
                   &process_id, &message_id,
                   &consumed) != 2 ||
            line[consumed] != '\0' ||
            process_id < 1 || process_id > 2 ||
            message_id < 0 ||
            message_id >= WRITES_PER_PROCESS)
            goto failed;

        if (seen[process_id - 1][message_id]++)
            goto failed;

        lines++;
        line = strtok(NULL, "\n");
    }

    printf("\nExpected messages: %d\n",
           2 * WRITES_PER_PROCESS);

    printf("Received messages: %d\n", lines);

    if (lines != 2 * WRITES_PER_PROCESS)
        goto failed;

    printf("No missing or corrupted messages\n");
    printf("PASSED\n");

    printf("\n[TEST 7] Final Buffer State\n");

    if (get_count(fd, &count) || count != 0)
        goto failed;

    printf("Buffered bytes: %u\n", count);
    printf("PASSED\n");

    close(fd);

    printf("\n========================================\n");
    printf("     ALL 7 DEVICE TESTS PASSED\n");
    printf("========================================\n");

    return 0;

failed:
    fprintf(stderr, "\nDEVICE TEST FAILED\n");
    close(fd);
    return 1;
}
