#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <unistd.h>

#include "game.h"
#include "init.h"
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
        if (request.code != 2) {
            continue;
        }

        printf("\n\t[Serveur d'affichage : lecture du catalogue...]\n");
        sleep(1);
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

        printf("\n\t[Le serveur d'affichage reste en standby.]\n");
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    shmdt(globMem);
    return EXIT_SUCCESS;
}
