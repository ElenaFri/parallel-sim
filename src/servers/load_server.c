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
    char* url = argv[1];
	
	// Téléchargement
    if (url != NULL) {
		char newGame[25];
		int i = gamesOnServer;
		printf("\n\tComment s'appelle le nouveau jeu que vous voulez télécharger?\n=> ");
		scanf("%s", newGame);

		addGame(newGame, globMem);
		printf("\tTéléchargement depuis %s...\n", url);
		downloadingGame(i, newGame);
		return EXIT_SUCCESS;
	}

    return EXIT_FAILURE;
}
