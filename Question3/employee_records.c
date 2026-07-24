#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct employee {
    int id;
    char name[32];
    double salary;
};

static void die(const char *operation)
{
    perror(operation);
    exit(EXIT_FAILURE);
}

static void write_all(int fd, const void *buffer, size_t count)
{
    const char *cursor = buffer;
    while (count > 0) {
        ssize_t written = write(fd, cursor, count);
        if (written == -1) {
            if (errno == EINTR) continue;
            die("write");
        }
        cursor += written;
        count -= (size_t)written;
    }
}

static void read_all(int fd, void *buffer, size_t count)
{
    char *cursor = buffer;
    while (count > 0) {
        ssize_t received = read(fd, cursor, count);
        if (received == 0) {
            fputs("Unexpected end of file\n", stderr);
            exit(EXIT_FAILURE);
        }
        if (received == -1) {
            if (errno == EINTR) continue;
            die("read");
        }
        cursor += received;
        count -= (size_t)received;
    }
}

static off_t record_offset(size_t index)
{
    return (off_t)(index * sizeof(struct employee));
}

static void update_salary(int fd, size_t index, double salary)
{
    off_t offset = record_offset(index) + (off_t)offsetof(struct employee, salary);
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) die("lseek update");
    write_all(fd, &salary, sizeof salary);
}

static struct employee read_record(int fd, size_t index)
{
    struct employee record;
    if (lseek(fd, record_offset(index), SEEK_SET) == (off_t)-1) {
        die("lseek read");
    }
    read_all(fd, &record, sizeof record);
    return record;
}

int main(void)
{
    const char *path = "employees.dat";
    struct employee records[] = {
        {1001, "Asha Rao", 52000.0},
        {1002, "Bilal Khan", 61000.0},
        {1003, "Chen Li", 57500.0}
    };

    int fd = open(path, O_CREAT | O_TRUNC | O_RDWR, 0600);
    if (fd == -1) die("open");
    printf("Created %s with permission mode 0600\n", path);

    write_all(fd, records, sizeof records);
    printf("Wrote %zu fixed-size employee records\n",
           sizeof records / sizeof records[0]);

    update_salary(fd, 1, 65000.0);
    puts("Updated record 1 salary in place (employee ID 1002)");

    for (size_t i = 0; i < sizeof records / sizeof records[0]; ++i) {
        struct employee item = read_record(fd, i);
        printf("Record %zu: id=%d, name=%s, salary=%.2f\n",
               i, item.id, item.name, item.salary);
    }

    if (close(fd) == -1) die("close");
    puts("Closed the file descriptor");
    return EXIT_SUCCESS;
}
