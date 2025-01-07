#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Affiche la liste des jeux disponibles, téléchargés ou pas.
int main(int argc, char *argv[]) {
    // Vérification des arguments
    if (argc != 1) {
        fprintf(stderr, "Error. Usage : %s\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Salutations
    printf("\n\t[Je suis le serveur d'affichage.]\n");

    // Récupérer la variable d'environnement pour la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "Shared memory ID not found in environment variable.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str); 
    globMem = shmat(shmid, NULL, 0); // Attacher à la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("shmat failed");
        return EXIT_FAILURE;
    }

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
        if (globMem->games[i].code != NULL) {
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

    // Nettoyage
    shmdt(globMem);
    
    // Salutations
    printf("\n\t[Je suis le serveur d'affichage, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
