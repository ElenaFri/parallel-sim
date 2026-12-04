#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "init.h"

int main(int argc, char* argv[]) {
    if (argc != 1) {
        fprintf(stderr, "Usage : %s\n", argv[0]);
        return EXIT_FAILURE;
    }
    printf("\n\t[Je suis le serveur d'affichage.]\n");
    if (attachGlobalMemoryFromEnv() != 0) {
        return EXIT_FAILURE;
    }

    printf("\n\tLecture de la base de données...\n");
    printf("\tJeux disponibles sur le serveur :\n");
    printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
    printf(" -------------------------------------------------------------------------\n");
    for (int i = 0; i < GAMES_NB; i++) {
        if (globMem->games[i].name[0] == '\0') {
            continue;
        }
        printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
               i + 1,
               globMem->games[i].name,
               statusToString(globMem->gameStatuses[i]),
               globMem->games[i].size);
    }

    detachGlobalMemory();
    printf("\n\t[Je suis le serveur d'affichage, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
