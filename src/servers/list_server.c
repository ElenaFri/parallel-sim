// list_server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    
    // Vérifier le nombre de jeux disponibles
    printf("\n\tLecture de la base de données...\n");
    sleep(1); // Temporisation demandée
    if (gamesOnServer == 0) {
        printf("\tAucun jeu disponible.\n");
        return -1;
    }

    // Afficher l'en-tête
    printf("\tJeux disponibles sur le serveur :\n");
    printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
    printf(" -------------------------------------------------------------------------\n");

    // Afficher le tableau
    for (int i = 0; i < gamesOnServer; i++) {
        // Compter les jeux téléchargés
        if (globMem->games[i].code != NULL) {
            gamesDownloaded++;
        }

        // Afficher les détails du jeu avec un formatage convenable
        printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
            i + 1,
            globMem->games[i].name,
            statusToString(globMem->gameStatuses[i]),
            globMem->games[i].size);
    }
    
    return EXIT_SUCCESS;
}
