#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <time.h>
#include <unistd.h>

#include "game.h"
#include "init.h"
#include "io.h"
#include "launcher.h"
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
        if (request.code != 5) {
            continue;
        }

        int gameIndex = getGameIndex(request.name);
        if (gameIndex < 0 || globMem->games[gameIndex].code[0] == '\0') {
            printf("\tLe jeu %s est introuvable ou n'est pas téléchargé.\n", request.name);
            continue;
        }

        printf("\n\t[Serveur de lancement solo : %s contre l'ordinateur.]\n", request.name);
        srand((unsigned int)time(NULL));
        int previousSessionCount = session_count;
        initSession(request.name, NULL);
        if (session_count == previousSessionCount) {
            continue;
        }

        printf("\n========%s : MODE SOLO\n", request.name);
        for (int i = 0; i < 20; i++) {
            fflush(stdout);
            sleep(1);
            printf(".");
        }
        printf("\n");
        obtainScore();
        viewScore();

        SessionResult result;
        snprintf(result.game, sizeof(result.game), "%s", request.name);
        snprintf(result.player2, sizeof(result.player2), "%s",
                 sessions[session_count - 1].player2);
        result.winner = sessions[session_count - 1].winner;
        if (write_all(SESSION_RESULT_FD, &result, sizeof(result)) != 0) {
            fprintf(stderr, "Impossible de transmettre la partie au serveur principal.\n");
        }

        printf("\n\t[Le serveur de lancement solo reste en standby.]\n");
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    shmdt(globMem);
    return EXIT_SUCCESS;
}
