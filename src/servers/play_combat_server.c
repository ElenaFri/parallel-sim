#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "game.h"
#include "init.h"
#include "launcher.h"
#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage : %s <nom_du_jeu>\n", argv[0]);
        return 255;
    }
    if (attachGlobalMemoryFromEnv() != 0) {
        return 255;
    }

    int index = getGameIndex(argv[1]);
    if (index < 0 || globMem->games[index].code[0] == '\0') {
        fprintf(stderr, "Le jeu %s est absent ou n'est pas téléchargé.\n", argv[1]);
        detachGlobalMemory();
        return 255;
    }

    srand((unsigned int)time(NULL));
    printf("\n\t[Je suis le serveur de lancement de jeu.]\n");
    printf("\n========%s : MODE COMBAT\n", argv[1]);
    initOpponents();
    int opponent = chooseOpponent();
    if (opponent < 0 || opponents == NULL || opponents[opponent] == NULL) {
        fprintf(stderr, "Aucun adversaire disponible.\n");
        opponentsQuit();
        detachGlobalMemory();
        return 255;
    }

    initSession(argv[1], opponents[opponent]->name);
    if (session_count == 0) {
        opponentsQuit();
        detachGlobalMemory();
        return 255;
    }
    printf("Appuyez sur Entrée pour connaître le résultat.\n");
    (void)getchar();
    obtainScore();
    viewScore();
    int winner = sessions[session_count - 1].winner;

    freeAllSessions();
    opponentsQuit();
    detachGlobalMemory();
    printf("\n\t[Je suis le serveur de lancement en mode combat, j'ai terminé.]\n");
    /* Code de sortie transmis au serveur principal : 2 * index adversaire + vainqueur */
    return opponent * 2 + winner;
}
