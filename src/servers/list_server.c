#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Affiche la liste des jeux disponibles, téléchargés ou pas.
int main() 
{
    // Récupérer la variable d'environnement pour la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) 
	{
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
            perror("Erreur lors de la lecture dans le pipe");
            break;
        }

        if (request.code == 2) { // Afficher les jeux disponibles
			printf("\n\t[Je suis le serveur d'affichage, je listerai pour vous tous les jeux que nous avons.]\n");
			
			// Vérifier le nombre de jeux disponibles
			printf("\n\tLecture de la base de données...\n");
			sleep(1); // Temporisation demandée

			// Afficher l'en-tête
			printf("\tJeux disponibles sur le serveur :\n");
			printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
			printf(" -------------------------------------------------------------------------\n");

			// Afficher le tableau
			for (int i = 0; i < GAMES_NB; i++) {
				// Compter les jeux téléchargés
				if (globMem->games[i].code != NULL) 
				{
					gamesDownloaded++;
				}

				if (globMem->games[i].size > 0.0) {
					// Afficher les détails du jeu avec un formatage convenable
					printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
						i + 1,
						globMem->games[i].name,
						statusToString(globMem->gameStatuses[i]),
						globMem->games[i].size);
				}
			}
			printf("\n\t[Je suis le serveur d'affichage, j'ai terminé mais je reste en standby.]\n");
			
			// Afficher le menu
			viewMenu();
			printf("\r\t");
			fflush(stdout);
        }
    }
    // Nettoyage
    shmdt(globMem);
    
    return EXIT_SUCCESS;
}
