#include <errno.h>
#include <limits.h>
#include <time.h>
#include "init.h"
#include "server.h"

static void termination_handler(int signum) {
    (void)signum;
    shutdown_requested = 1;
}

static int parse_port(const char *text, int *port) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (text == end || errno != 0 || *end != '\0' || value < 1 || value > 65535) {
        return -1;
    }
    *port = (int)value;
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int port;
    if (parse_port(argv[1], &port) != 0) {
        fprintf(stderr, "Port invalide : %s (attendu : 1-65535)\n", argv[1]);
        return EXIT_FAILURE;
    }

    struct sigaction action = {0};
    action.sa_handler = termination_handler;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) < 0 || sigaction(SIGTERM, &action, NULL) < 0) {
        perror("Impossible d'installer les gestionnaires de signal");
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    initGlobalMemory();
    launchServers();

    int result = create_socket(port);
    end();
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
