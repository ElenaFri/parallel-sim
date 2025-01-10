#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
int main() {
    // Récupérer la variable d'environnement pour la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "ID de mémoire partagée introuvable dans la variable d'environnement.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // attacher la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("erreur de shmat");
        return EXIT_FAILURE;
    }
    
    // Boucle principale
    OpRequest request;
    memset(&request, 0, sizeof(OpRequest));
    while (1) {
        // Read the request from stdin (which is a duplicated pipe)
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
            perror("Erreur lors de la lecturee dans le pipe");
            break;
        }

        if (request.code == 3) { // Télécharger un jeu spécifique
			printf("\n\t[Je suis le serveur de téléchargement, je vais télécharger depuis %s.]\n", request.url);
			// Téléchargement
			if (request.url != NULL) {
				char newGame[25];
				printf("\n\tMais dites-moi comment s'appelle le nouveau jeu que vous voulez télécharger?\n=> ");
				scanf("%s", newGame);

				addGame(newGame, globMem);
				int i = getGameIndex(newGame);
				printf("\tTéléchargement depuis %s...\n", request.url);
				downloadingGame(i, newGame);
				globMem->gameStatuses[i] = OP_READY;
				
				// Détacher de la mémoire partagée avant de quitter
				shmdt(globMem);
				return EXIT_SUCCESS;
			}
		}
	}

	// Détacher de la mémoire partagée avant de quitter
	shmdt(globMem);

    return EXIT_FAILURE;
}
