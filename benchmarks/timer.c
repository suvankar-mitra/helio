#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#else
#define _DEFAULT_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static struct timespec monotonic_time(void) {
    struct timespec stamp;
    if (clock_gettime(CLOCK_MONOTONIC, &stamp) != 0) {
        perror("clock_gettime");
        exit(1);
    }
    return stamp;
}

static double timeval_milliseconds(struct timeval value) {
    return value.tv_sec * 1000.0 + value.tv_usec / 1000.0;
}

static long peak_rss_kib(const struct rusage *usage) {
#ifdef __APPLE__
    return usage->ru_maxrss / 1024;
#else
    return usage->ru_maxrss;
#endif
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: timer <child-stdout-file> <command> [args...]\n", stderr);
        return 2;
    }

    posix_spawn_file_actions_t actions;
    int error = posix_spawn_file_actions_init(&actions);
    if (error == 0) {
        error = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, argv[1],
                                                O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (error != 0) posix_spawn_file_actions_destroy(&actions);
    }
    if (error != 0) {
        fprintf(stderr, "cannot set up benchmark output: %s\n", strerror(error));
        return 1;
    }

    pid_t child;
    struct timespec start = monotonic_time();
    error = posix_spawnp(&child, argv[2], &actions, NULL, argv + 2, environ);
    posix_spawn_file_actions_destroy(&actions);
    if (error != 0) {
        fprintf(stderr, "%s: %s\n", argv[2], strerror(error));
        return 1;
    }

    int status;
    struct rusage usage;
    while (wait4(child, &status, 0, &usage) < 0) {
        if (errno == EINTR) continue;
        perror("waitpid");
        return 1;
    }
    struct timespec end = monotonic_time();

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (WIFSIGNALED(status))
            fprintf(stderr, "%s terminated by signal %d\n", argv[2], WTERMSIG(status));
        else
            fprintf(stderr, "%s exited with status %d\n", argv[2], WEXITSTATUS(status));
        return 1;
    }

    double milliseconds = (end.tv_sec - start.tv_sec) * 1000.0 +
                          (end.tv_nsec - start.tv_nsec) / 1000000.0;
    double cpu_milliseconds = timeval_milliseconds(usage.ru_utime) +
                              timeval_milliseconds(usage.ru_stime);
    double cpu_percent = milliseconds > 0 ? cpu_milliseconds * 100.0 / milliseconds : 0;
    printf("%.6f %.6f %ld %.6f\n", milliseconds, cpu_milliseconds,
           peak_rss_kib(&usage), cpu_percent);
    return 0;
}
