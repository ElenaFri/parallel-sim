#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <unistd.h>

#include "game.h"
#include "init.h"
#include "input.h"
#include "io.h"
#include "server.h"

int main(void) {
    char* shmIdString = getenv("SHM_ID");
    if (shmIdString == NULL) {
        fprintf(stderr, "ID de mémoire partagée introuvable dans SHM_ID.\n");
        return EXIT_FAILURE;
    }

    globMem = shmat(atoi(shmIdString), NULL, 0);
    if (globMem == (Memory*)-1) {
        perror("Erreur de shmat");
        return EXIT_FAILURE;
    }

    OpRequest request;
    for (;;) {
        int readResult = read_all(STDIN_FILENO, &request, sizeof(request));
        if (readResult == 0) {
            break;
        }
        if (readResult < 0) {
            perror("Erreur de lecture du pipe");
            break;
        }
        if (request.code != 3) {
            continue;
        }

        printf("\n\t[Serveur de téléchargement : demande depuis %s.]\n", request.url);
        char newGame[sizeof(request.name)];
        if (request.url[0] == '\0' || !isValidDownloadUrl(request.url) ||
            gameNameFromUrl(request.url, newGame, sizeof(newGame)) != 0) {
            printf("\tURL invalide ou nom du jeu trop long.\n");
        } else {
            int index = addGame(newGame, globMem);
            if (index < 0) {
                printf("\tImpossible d'ajouter %s : le catalogue est plein ou le nom est invalide.\n", newGame);
            } else if (globMem->games[index].code[0] != '\0') {
                printf("\t%s est déjà téléchargé.\n", newGame);
            } else if (downloadingGame(index, newGame) != 0) {
                printf("\tÉchec du téléchargement de %s.\n", newGame);
            } else {
                printf("\n\tTéléchargement de %s terminé.\n", newGame);
            }
        }

        printf("\n\t[Le serveur de téléchargement reste en standby.]\n");
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    shmdt(globMem);
    return EXIT_SUCCESS;
}
