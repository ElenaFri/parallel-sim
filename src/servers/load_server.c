#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "init.h"
#include "input.h"
#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage : %s <url_de_téléchargement>\n", argv[0]);
        return EXIT_FAILURE;
    }
    printf("\n\t[Je suis le serveur de chargement.]\n");
    if (!isValidDownloadUrl(argv[1])) {
        fprintf(stderr, "URL invalide.\n");
        return EXIT_FAILURE;
    }

    if (attachGlobalMemoryFromEnv() != 0) {
        return EXIT_FAILURE;
    }

    char newGame[25];
    if (gameNameFromUrl(argv[1], newGame, sizeof(newGame)) != 0) {
        fprintf(stderr, "Impossible d'extraire un nom de jeu valide depuis l'URL.\n");
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    int index = addGame(newGame, globMem);
    if (index < 0) {
        fprintf(stderr, "Impossible d'ajouter %s : le catalogue est plein ou le nom est invalide.\n", newGame);
        detachGlobalMemory();
        return EXIT_FAILURE;
    }
    if (globMem->games[index].code[0] != '\0') {
        printf("\t%s est déjà téléchargé.\n", newGame);
        detachGlobalMemory();
        return EXIT_SUCCESS;
    }

    printf("\tUn nouveau jeu, %s, sera téléchargé depuis %s.\n", newGame, argv[1]);
    if (downloadingGame(index, newGame) != 0) {
        globMem->gameStatuses[index] = OP_FAILED;
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    detachGlobalMemory();
    printf("\n\t[Je suis le serveur de chargement, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
