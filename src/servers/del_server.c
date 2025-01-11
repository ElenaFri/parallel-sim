#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

extern int gamesDownloaded;

// Supprime un jeu téléchargé de la base de données.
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
    while (1) 
    {
        // Lire dans l'entrée standard (i.e. un pipe dupliqué)
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
            perror("Erreur lors de la lecturee dans le pipe");
            break;
        }

        if (request.code == 4) { // Supprimer un jeu spécifique
			printf("\n\t[Je suis le serveur de suppression, je vais supprimer %s, comme vous l'aviez demandé.]\n", request.name);
			
			// Suppression
			printf("\n\tTentative de suppression du code...\n");
			sleep(2); // temporisation demandée
			
			int i = getGameIndex(request.name);

			if (globMem->games[i].code == NULL) {
				printf("\n\t%s n'a pas encore été téléchargé, rien à supprimer.\n", request.name);
				return EXIT_FAILURE;
			}

			// Si le jeu a été téléchargé, libérer le code
			globMem->games[i].code = NULL;
			globMem->gameStatuses[i] = OP_UNAVAILABLE;

			// Mettre à jour le compteur des téléchargements
			gamesDownloaded--;

			printf("\tLe code de %s a été supprimé avec succès.\n", request.name);
			
			printf("\n\t[Je suis le serveur de suppression, j'ai terminé mais je reste en standby.]\n");
			
			// Afficher le menu
			viewMenu();
			printf("\r\t");
			fflush(stdout);
        }
    }
	// Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_SUCCESS;
}
