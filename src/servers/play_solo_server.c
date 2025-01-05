#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Lance le jeu en mode solo.
int main(int argc, char *argv[]) {
	// Vérification de l'argument
    if (argc < 2) {
        fprintf(stderr, "Error. Usage : %s <game_name>\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    srand(time(NULL));
    char* name = argv[1];
	
	// Jeu
    printf("\n========%s : MODE COMBAT\n", name);
	int opponent = chooseOpponent();
	initSession(name, opponents[opponent]->name);
	printf("Appuyez pour connaître le résultat.");
	while (getchar() != '\n'); // pour consommer les données d'avant
	getchar(); // jusqu'à ce que le joueur appuie sur 'Entrée', comme demandé par le CdCs
	obtainScore();
	viewScore();
    return EXIT_SUCCESS;
}
