#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Vérifie la présence d'un jeu sur le serveur.
int main(int argc, char *argv[]) {
    // Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <game_name>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Salutations
    printf("\n\t[Je suis le serveur de recherche.]\n\n");
    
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

    
    char* gameName = argv[1];
    int index = getGameIndex(gameName);

    // Utiliser la logique de recherche de jeu
    if (index == -1) { 
        printf("\tDésolé, ce jeu n'est pas dans notre base de données.\n");
        return EXIT_FAILURE; 
    } else {
        printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", gameName);
        
        // Demander si l'utilisateur souhaite télécharger le jeu
        char resp;
        printf("\tTélécharger ? (o/n)\n=> ");
        scanf(" %c", &resp);
        
        printf("\tTéléchargement rapide...\n");

        if (resp == 'o' || resp == 'O') {
            if (downloadingGame(index, gameName) != 0) {
                printf("Erreur lors du téléchargement de %s.\n", gameName);
                return EXIT_FAILURE;
            }
        } else {
            printf("\t%s ne sera pas téléchargé.\n", gameName);
        }
    }
    
    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

	// Salutations
	printf("\n\t[Je suis serveur de recherche, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
