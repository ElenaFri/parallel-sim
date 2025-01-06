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
int main(int argc, char *argv[]) {
    // Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <game_name>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Salutations
    printf("\n\t[Je suis le serveur de suppression.]\n\n");
    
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
    
    char* name = argv[1];
    int i = getGameIndex(name);
    
   
    // Suppression
    printf("\tTentative de suppression du code...\n");
	sleep(2); // temporisation demandée
	
	if (globMem->games[i].code == NULL) {
		printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
		return EXIT_FAILURE;
	}

	// Si le jeu a été téléchargé, libérer le code
    globMem->games[i].code = NULL;
    globMem->gameStatuses[i] = OP_UNAVAILABLE;

    // Mettre à jour le compteur des téléchargements
    gamesDownloaded--;

    printf("\tLe code de '%s' a été supprimé avec succès.\n", name);
    
    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);
    
    // Salutations
    printf("\n\t[Je suis le serveur de suppression, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
