#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    DIR *dir;
    struct dirent *entry;
    char *pattern;
    int found = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s \'pattern\'\n", argv[0]);
        return 1;
    }

    pattern = argv[1];

    if (strchr(pattern, '/') != NULL) {
        fprintf(stderr, "Pattern must not contain '/'\n");
        return 1;
    }

    dir = opendir(".");

    if (dir == NULL) {
        perror("opendir");
        return 1;
    }

    errno = 0;

    while ((entry = readdir(dir)) != NULL) {
        char *name = entry->d_name;
        int i = 0, j = 0;
        int star = -1, pos = -1;

        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            continue;
        }

        while (name[j] != '\0') {
            if (pattern[i] == name[j] || pattern[i] == '?') {
                i++;
                j++;
            }
            else if (pattern[i] == '*') {
                star = i++;
                pos = j;
            }
            else if (star != -1) {
                i = star + 1;
                j = ++pos;
            }
            else {
                break;
            }
        }

        while (pattern[i] == '*') {
            i++;
        }

        if (pattern[i] == '\0' && name[j] == '\0') {
            printf("%s\n", name);
            found = 1;
        }
    }

    if (errno != 0) {
        perror("readdir");
        return 1;
    }

    if (found == 0) {
        fprintf(stderr, "No such files. Pattern: %s\n", pattern);
    }

    return 0;
}
