#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
        if (request.code != 1) {
            continue;
        }

        printf("\n\t[Serveur de recherche : demande concernant %s.]\n", request.name);
        int index = getGameIndex(request.name);
        const char* gameName = index >= 0 ? globMem->games[index].name : request.name;
        if (index < 0) {
            printf("\n\tDésolé, %s n'est pas dans notre base de données.\n", request.name);
        } else if (globMem->games[index].code[0] != '\0') {
            printf("\n\t%s est déjà téléchargé et prêt.\n", gameName);
        } else {
            printf("\n\t%s est disponible pour téléchargement.\n", gameName);
            printf("\tTéléchargement rapide...\n");
            if (downloadingGame(index, gameName) != 0) {
                printf("\tErreur de téléchargement de %s.\n", gameName);
            }
        }

        printf("\n\t[Le serveur de recherche reste en standby.]\n");
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    shmdt(globMem);
    return EXIT_SUCCESS;
}
