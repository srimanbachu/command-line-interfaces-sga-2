#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { CHILDREN = 3, TIMEOUT_SECONDS = 3, TERM_GRACE_SECONDS = 1 };

struct child_info {
    pid_t pid;
    time_t started;
    time_t term_sent;
    bool running;
};

static void child_work(int number)
{
    printf("Child %d started (PID %ld)\n", number, (long)getpid());
    fflush(stdout);

    if (number == CHILDREN - 1) {
        if (signal(SIGTERM, SIG_IGN) == SIG_ERR) {
            perror("signal");
            _exit(EXIT_FAILURE);
        }
        for (;;) {
            pause(); /* Simulate a worker that even ignores graceful shutdown. */
        }
    }

    sleep((unsigned int)(number + 1));
    printf("Child %d completed normally\n", number);
    fflush(stdout);
    _exit(number);
}

static int find_child(const struct child_info children[], pid_t pid)
{
    for (int i = 0; i < CHILDREN; ++i) {
        if (children[i].pid == pid) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    struct child_info children[CHILDREN] = {0};
    int running = 0;

    setvbuf(stdout, NULL, _IONBF, 0);

    for (int i = 0; i < CHILDREN; ++i) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            child_work(i);
        }

        children[i] = (struct child_info){
            .pid = pid,
            .started = time(NULL),
            .term_sent = 0,
            .running = true
        };
        ++running;
        printf("Parent created child %d with PID %ld\n", i, (long)pid);
    }

    while (running > 0) {
        int status;
        pid_t pid;

        while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
            int i = find_child(children, pid);
            if (i >= 0 && children[i].running) {
                children[i].running = false;
                --running;
            }

            if (WIFEXITED(status)) {
                printf("Parent reaped PID %ld; exit status=%d\n",
                       (long)pid, WEXITSTATUS(status));
            } else if (WIFSIGNALED(status)) {
                printf("Parent reaped PID %ld; signal=%d\n",
                       (long)pid, WTERMSIG(status));
            }
        }

        if (pid == -1 && errno != ECHILD) {
            perror("waitpid");
            return EXIT_FAILURE;
        }

        time_t now = time(NULL);
        for (int i = 0; i < CHILDREN; ++i) {
            if (!children[i].running) {
                continue;
            }

            if (children[i].term_sent == 0 &&
                now - children[i].started >= TIMEOUT_SECONDS) {
                printf("PID %ld timed out; sending SIGTERM\n",
                       (long)children[i].pid);
                if (kill(children[i].pid, SIGTERM) == -1 && errno != ESRCH) {
                    perror("kill(SIGTERM)");
                }
                children[i].term_sent = now;
            } else if (children[i].term_sent != 0 &&
                       now - children[i].term_sent >= TERM_GRACE_SECONDS) {
                printf("PID %ld ignored SIGTERM; sending SIGKILL\n",
                       (long)children[i].pid);
                if (kill(children[i].pid, SIGKILL) == -1 && errno != ESRCH) {
                    perror("kill(SIGKILL)");
                }
                children[i].term_sent = now + 3600;
            }
        }

        if (running > 0) {
            struct timespec delay = {.tv_sec = 0, .tv_nsec = 100000000L};
            nanosleep(&delay, NULL);
        }
    }

    puts("All children were reaped; no zombies remain.");
    return EXIT_SUCCESS;
}
