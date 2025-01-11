#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Ajoute le jeu dans la base de données, en le téléchargeant depuis l'adresse en paramètre
int main(int argc, char *argv[]) {
	// Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <download_link>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Salutations
    printf("\n\t[Je suis le serveur de chargement.]\n");
    
    // Récupérer la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "Shared memory ID not found in environment variable.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // attacher à la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("shmat failed");
        return EXIT_FAILURE;
    }
    
    char* url = argv[1];
	
	// Téléchargement
    if (url != NULL) {
		char newGame[25]; // tampon pour le nom du nouveau jeu
		char* start = strstr(url, "://"); // trouver "://"
		char* end = strchr(url, '.'); // trouver le premier point

		if (start != NULL) {
			start += 3; // Passer "://"
					
			size_t length;
			if (end != NULL) {
				// Si le point existe
				length = end - start;
			} else {
				// S'il n'y a pas de point, aller jusqu'à la fin de la chaîne
				length = strlen(start);
			}
					
			// Pour éviter l'overflow
			if (length >= sizeof(newGame)) {
				length = sizeof(newGame) - 1;
			}
					
			strncpy(newGame, start, length);
			newGame[length] = '\0';
			newGame[0] = toupper(newGame[0]); // mettre la première lettre en majuscule
		} else {
			fprintf(stderr, "URL invalide.\n");
			return EXIT_FAILURE;
		}

		printf("\n\tUn nouveau jeu, %s sera téléchargé depuis %s.\n", newGame, url);
                
        addGame(newGame, globMem);
        int i = getGameIndex(newGame);
        downloadingGame(i, newGame);
		globMem->gameStatuses[i] = OP_READY;
		
		// Détacher de la mémoire partagée avant de quitter
		shmdt(globMem);
		
		// Salutations
		printf("\n\t[Je suis serveur de chargement, j'ai terminé.]\n");
		
		return EXIT_SUCCESS;
	}
	
	// Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);
    
    return EXIT_FAILURE;
}
