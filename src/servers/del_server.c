#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "game.h"
#include "init.h"
#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage : %s <nom_du_jeu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    printf("\n\t[Je suis le serveur de suppression.]\n\n");
    if (attachGlobalMemoryFromEnv() != 0) {
        return EXIT_FAILURE;
    }

    const char* name = argv[1];
    int index = getGameIndex(name);
    if (index < 0) {
        fprintf(stderr, "Le jeu %s n'existe pas dans le catalogue.\n", name);
        detachGlobalMemory();
        return EXIT_FAILURE;
    }
    if (globMem->games[index].code[0] == '\0') {
        printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
        globMem->gameStatuses[index] = OP_UNAVAILABLE;
        detachGlobalMemory();
        return EXIT_FAILURE;
    }

    printf("\tTentative de suppression du code...\n");
    sleep(2);
    int result = clearGameDownload(&globMem->games[index], &globMem->gameStatuses[index]);
    if (result != 0) {
        fprintf(stderr, "Impossible de supprimer le code de %s.\n", name);
    } else {
        printf("\tLe code de '%s' a été supprimé avec succès.\n", name);
    }

    detachGlobalMemory();
    printf("\n\t[Je suis le serveur de suppression, j'ai terminé.]\n");
    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
