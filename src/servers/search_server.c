#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>

#include "game.h"
#include "init.h"
#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage : %s <nom_du_jeu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    printf("\n\t[Je suis le serveur de recherche.]\n\n");
    if (attachGlobalMemoryFromEnv() != 0) {
        return EXIT_FAILURE;
    }

    const char* gameName = argv[1];
    int index = getGameIndex(gameName);
    if (index < 0) {
        printf("\tDésolé, %s n'est pas dans notre base de données.\n", gameName);
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    gameName = globMem->games[index].name; // la réponse nomme le jeu exact

    if (globMem->games[index].code[0] != '\0') {
        printf("\t%s est déjà téléchargé et prêt.\n", gameName);
        globMem->gameStatuses[index] = OP_READY;
        detachGlobalMemory();
        return EXIT_SUCCESS;
    }

    printf("\t%s est disponible pour le téléchargement.\n", gameName);
    printf("\tTélécharger ? (o/n)\n=> ");
    char answer[16];
    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        globMem->gameStatuses[index] = OP_UNAVAILABLE;
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    if (answer[0] != 'o' && answer[0] != 'O') {
        printf("\t%s ne sera pas téléchargé.\n", gameName);
        globMem->gameStatuses[index] = OP_UNAVAILABLE;
        detachGlobalMemory();
        return EXIT_SUCCESS;
    }

    printf("\tTéléchargement rapide...\n");
    int result = downloadingGame(index, gameName);
    if (result != 0) {
        fprintf(stderr, "Erreur lors du téléchargement de %s.\n", gameName);
        globMem->gameStatuses[index] = OP_FAILED;
    }
    detachGlobalMemory();
    printf("\n\t[Je suis le serveur de recherche, j'ai terminé.]\n");
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
