#include "input.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

int parseMenuChoice(const char* input, int* choice) {
    if (input == NULL || choice == NULL) {
        return -1;
    }

    while (isspace((unsigned char)*input)) {
        input++;
    }
    if (*input == '\0') {
        return -1;
    }

    errno = 0;
    char* end;
    long value = strtol(input, &end, 10);
    if (end == input || errno != 0) {
        return -1;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || value < 1 || value > 7) {
        return -1;
    }

    *choice = (int)value;
    return 0;
}

int isValidDownloadUrl(const char* url) {
    if (url == NULL) {
        return 0;
    }

    const char* host = NULL;
    if (strncmp(url, "http://", 7) == 0) {
        host = url + 7;
    } else if (strncmp(url, "https://", 8) == 0) {
        host = url + 8;
    } else if (strncmp(url, "ftp://", 6) == 0) {
        host = url + 6;
    } else if (strncmp(url, "www.", 4) == 0) {
        host = url + 4;
    }

    return host != NULL && host[0] != '\0' && host[0] != '/' &&
           host[0] != '?' && host[0] != '#' && host[0] != ':';
}
