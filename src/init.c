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
		printf("\n\t[Je suis le serveur principal.\n\t Je suis capable de lancer d'autres serveurs, qui se spécialisent chacun en une opération.]\n");
}

// Afficher l'entête du menu
void showPrompt() {
	enterServer();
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
