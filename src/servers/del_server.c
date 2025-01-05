#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Supprime un jeu téléchargé de la base de données.
int main(int argc, char *argv[]) {
    // Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <game_name>\n", argv[0]);
        return EXIT_FAILURE;
    }
    char* name = argv[1];
   
    // Suppression
    printf("\tTentative de suppression du code...\n");
	sleep(2); // temporisation demandée

	int i = getGameIndex(name);
	if (globMem->games[i].code == NULL) {
		printf("\t%s n'a pas encore été téléchargé, rien à supprimer.\n", name);
		return EXIT_FAILURE;
	}

	// Si le jeu a été téléchargé, libérer le code
    free(globMem->games[i].code);
    globMem->games[i].code = NULL;
    globMem->gameStatuses[i] = OP_UNAVAILABLE;

    // Mettre à jour le compteur des téléchargements
    gamesDownloaded--;

    printf("\tLe code de '%s' a été supprimé avec succès.\n", name);
    return EXIT_SUCCESS;
}
