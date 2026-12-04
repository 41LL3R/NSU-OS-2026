#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <ulimit.h>
#include <errno.h>
#include <string.h>
#include <limits.h>
#include <inttypes.h>

extern char **environ;

void print_usage(const char *name)
{
    printf("Usage: %s [options]\n", name);
    printf("  -i           Print real and effective user/group IDs\n");
    printf("  -s           Become process group leader\n");
    printf("  -p           Print process IDs\n");
    printf("  -u           Print current ulimit\n");
    printf("  -Uvalue      Change ulimit\n");
    printf("  -c           Print maximum core file size\n");
    printf("  -Csize       Change maximum core file size\n");
    printf("  -d           Print current working directory\n");
    printf("  -v           Print environment variables\n");
    printf("  -Vname=value Set environment variable\n");
}

int main(int argc, char *argv[])
{
    int opt;

    if (argc == 1) {
        print_usage(argv[0]);
        return 1;
    }

    while ((opt = getopt(argc, argv, "ispuU:cC:dvV:")) != -1) {

        switch (opt) {

            case 'i':
                printf("Real UID: %u\n", (unsigned int)getuid());
                printf("Effective UID: %u\n", (unsigned int)geteuid());
                printf("Real GID: %u\n", (unsigned int)getgid());
                printf("Effective GID: %u\n", (unsigned int)getegid());
                break;

            case 's':
                if (setpgid(0, 0) == -1) {
                    perror("setpgid");
                }
                else {
                    printf("Process became process group leader\n");
                }
                break;

            case 'p':
                printf("PID: %d\n", (int)getpid());
                printf("PPID: %d\n", (int)getppid());
                printf("PGID: %d\n", (int)getpgrp());
                break;

            case 'u': {
                long limit = ulimit(UL_GETFSIZE);

                if (limit == -1) {
                    perror("ulimit");
                }
                else {
                    printf("Current ulimit: %ld blocks\n", limit);
                }
                break;
            }

            case 'U': {
                char *end;
                errno = 0;

                long value = strtol(optarg, &end, 10);

                if (errno != 0 || *optarg == '\0' || *end != '\0' || value < 0) {
                    fprintf(stderr, "Invalid ulimit value: %s\n", optarg);
                    break;
                }

                if (ulimit(UL_SETFSIZE, value) == -1) {
                    perror("ulimit");
                }
                else {
                    printf("New ulimit: %ld blocks\n", value);
                }
                break;
            }

            case 'c': {
                struct rlimit limit;

                if (getrlimit(RLIMIT_CORE, &limit) == -1) {
                    perror("getrlimit");
                }
                else if (limit.rlim_cur == RLIM_INFINITY) {
                    printf("Core file size: unlimited\n");
                }
                else {
                    printf("Core file size: %" PRIuMAX " bytes\n", (uintmax_t)limit.rlim_cur);
                }
                break;
            }

            case 'C': {
                char *end;
                errno = 0;

                uintmax_t value = strtoumax(optarg, &end, 10);

                if (errno != 0 || end == optarg || *end != '\0' || *optarg == '-') {
                    fprintf(stderr, "Invalid core size: %s\n", optarg);
                    break;
                }

                struct rlimit limit;

                if (getrlimit(RLIMIT_CORE, &limit) == -1) {
                    perror("getrlimit");
                    break;
                }

                if ((uintmax_t)(rlim_t)value != value) {
                    fprintf(stderr, "Core size is too large\n");
                    break;
                }

                if (limit.rlim_max != RLIM_INFINITY && (rlim_t)value > limit.rlim_max) {
                    fprintf(stderr, "Core size exceeds allowed limit\n");
                    break;
                }

                limit.rlim_cur = (rlim_t)value;

                if (setrlimit(RLIMIT_CORE, &limit) == -1) {
                    perror("setrlimit");
                }
                else {
                    printf("New core file size: %" PRIuMAX " bytes\n", value);
                }

                break;
            }

            case 'd': {
                char cwd[PATH_MAX];

                if (getcwd(cwd, sizeof(cwd)) == NULL) {
                    perror("getcwd");
                }
                else {
                    printf("Current directory: %s\n", cwd);
                }
                break;
            }

            case 'v': {
                printf("Environment variables:\n");

                for (char **env = environ; *env != NULL; env++) {
                    printf("%s\n", *env);
                }
                break;
            }

            case 'V': {
                char *equal = strchr(optarg, '=');

                if (equal == NULL || equal == optarg) {
                    fprintf(stderr, "Invalid environment variable: %s\n", optarg);
                    break;
                }

                *equal = '\0';

                if (setenv(optarg, equal + 1, 1) == -1) {
                    perror("setenv");
                }
                else {
                    printf("Variable %s set to %s\n", optarg, equal + 1);
                }
                break;
            }

            case '?':
                fprintf(stderr, "Unknown option or missing argument\n");
                print_usage(argv[0]);
                return 1;

            default:
                break;
        }
    }

    return 0;
}
