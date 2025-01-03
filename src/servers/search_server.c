#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    // Récupérer le nom du jeu
    char *gameName = argv[1];
    int index = getGameIndex(gameName);

    // Utiliser la logique de recherche de jeu
    if (index == -1) { 
        printf("\tDésolé, ce jeu n'est pas dans notre base de données.\n");
        return EXIT_FAILURE; 
    } else {
        printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", gameName);
        
        // Demander si l'utilisateur souhaite télécharger le jeu
        char resp;
        printf("Télécharger ? (o/n)\n=> ");
        scanf(" %c", &resp);

        if (resp == 'o' || resp == 'O') {
            if (downloadingGame(index, gameName) == 0) {
                printf("\t%s a été téléchargé avec succès.\n", gameName);
            } else {
                printf("Erreur lors du téléchargement de %s.\n", gameName);
                return EXIT_FAILURE;
            }
        } else {
            printf("\t%s ne sera pas téléchargé.\n", gameName);
        }
    }

    return EXIT_SUCCESS;
}
