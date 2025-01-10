#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <unistd.h>
#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Vérifie la présence d'un jeu sur le serveur.
int main() {
    // Récupérer la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "ID de mémoire partagée introuvable dans la variable d'environnement.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // attacher la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("erreur de shmat");
        return EXIT_FAILURE;
    }

    // Boucle principale
    OpRequest request;
    memset(&request, 0, sizeof(OpRequest));
    while (1) {
        // Lire dans l'entrée standard (i.e. un pipe dupliqué)
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
            perror("Erreur lors de la lecturee dans le pipe");
            break;
        }

        if (request.code == 1) { // Rechercher le jeu
            printf("\n\t[Je suis le serveur de recherche, je vais traiter votre demande concernant %s.]\n", request.name);
            int index = getGameIndex(request.name);

            if (index == -1) {
                printf("\n\tDésolé, %s n'est pas dans notre base de données.\n", request.name);
                continue;
            } else {
                printf("\n\t%s est disponible pour téléchargement.\n", request.name);
                // Simuler un téléchargement
                //printf("\tTélécharger ? (o/n)\n=> ");
                //char resp;
                //scanf(" %c", &resp);
                //if (resp == 'o' || resp == 'O') {
					printf("\tTéléchargement rapide...\n");
                    if (downloadingGame(index, request.name) != 0) {
                        printf("Erreur de téléchargement de %s.\n", request.name);
                        return EXIT_FAILURE;
                    }
                //} else {
                //    printf("\t%s ne sera pas téléchargé.\n", request.name);
                //}
            }
            
            printf("\n\t[Je suis le serveur de recherche, j'ai terminé mais je reste en standby.]\n");
            
            // Afficher le menu
			viewMenu();
			printf("\r\t");
			fflush(stdout);
        }
    }
    // Détacher la mémoire partagée avant de sortir
    shmdt(globMem);
    return EXIT_SUCCESS;
}
