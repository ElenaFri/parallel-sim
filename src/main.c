#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "init.h"
#include "launcher.h"
#include "server.h"

static void terminationHandler(int signalNumber) {
    (void)signalNumber;
    shutdownRequested = 1;
}

int main(void) {
    struct sigaction action = {0};
    action.sa_handler = terminationHandler;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("Impossible d'installer le gestionnaire SIGINT");
        return EXIT_FAILURE;
    }
    signal(SIGPIPE, SIG_IGN);
    installChildReaper();

    srand((unsigned int)time(NULL));
    initGlobalMemory();
    showPrompt();
    menu();
    freeAllSessions();
    return EXIT_SUCCESS;
}
