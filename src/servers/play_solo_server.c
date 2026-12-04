#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "game.h"
#include "init.h"
#include "launcher.h"
#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage : %s <nom_du_jeu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (attachGlobalMemoryFromEnv() != 0) {
        return EXIT_FAILURE;
    }

    int index = getGameIndex(argv[1]);
    if (index < 0 || globMem->games[index].code[0] == '\0') {
        fprintf(stderr, "Le jeu %s est absent ou n'est pas téléchargé.\n", argv[1]);
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    printf("\n\t[Je suis le serveur de lancement de jeu.]\n");
    printf("\n========%s : MODE SOLO\n", argv[1]);
    initSession(argv[1], NULL);
    if (session_count == 0) {
        detachGlobalMemory();
        return EXIT_FAILURE;
    }
    for (int i = 0; i < 20; i++) {
        fflush(stdout);
        sleep(1);
        printf(".");
    }
    printf("\n");
    obtainScore();
    viewScore();

    freeAllSessions();
    detachGlobalMemory();
    printf("\n\t[Je suis le serveur de lancement solo, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
