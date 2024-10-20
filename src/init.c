#include <stdio.h>

#include "init.h"

Memory* globMem; // Une variable globale, pour ne pas avoir à la passer partout en paramètre

// Initialise la base de données des jeux
void initGlobalMemory() {
		globMem = calloc(1, sizeof(Memory)); // Allocation de mémoire
    if (globMem == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour globMem.\n");
        exit(-1);
    }
		populate(globMem);
		printf("\tBase de données créée.\n\t%d jeux sont à votre disposition.\n", gamesOnServer);
}

// Afficher l'entête du menu
void showPrompt() {
	  printf("\n\t=== BIENVENUE SUR LE SERVEUR ===\n");
	  printf("\tQue souhaitez-vous faire ?\n");
}

// Libère la mémoire
void clean() {
		if (globMem != NULL) {
        freeMemory(globMem);
        free(globMem);
        globMem = NULL;
    }
}
