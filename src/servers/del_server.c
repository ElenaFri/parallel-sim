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
        if (request.code != 4) {
            continue;
        }

        printf("\n\t[Serveur de suppression : demande concernant %s.]\n", request.name);
        int index = getGameIndex(request.name);
        if (index < 0) {
            printf("\t%s n'existe pas dans le catalogue.\n", request.name);
        } else if (globMem->games[index].code[0] == '\0') {
            printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", request.name);
        } else if (clearGameDownload(&globMem->games[index], &globMem->gameStatuses[index]) != 0) {
            printf("\tImpossible de supprimer le code de %s.\n", request.name);
        } else {
            printf("\tLe code de %s a été supprimé avec succès.\n", request.name);
        }

        printf("\n\t[Le serveur de suppression reste en standby.]\n");
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    shmdt(globMem);
    return EXIT_SUCCESS;
}
