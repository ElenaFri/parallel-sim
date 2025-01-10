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
    // Salutations
    //printf("\n\t[Je suis le serveur de recherche.]\n\n");

    // Récupérer la mémoire partagée
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "Shared memory ID not found in environment variable.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // Attacher à la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("shmat failed");
        return EXIT_FAILURE;
    }

    // Boucle principale de traitement des commandes
    OpRequest request;
    memset(&request, 0, sizeof(OpRequest));
    while (1) {
        // Lecture de la demande du pipe
		if (read(pipeFds[0][0], &request, sizeof(OpRequest)) <= 0) {
			perror("Erreur lors de la lecture du pipe");
			break;
		}

		printf("Code transmis : %d\n", request.code);
        printf("Nom du jeu : %s\n", request.name);

        // Vérification du code de l'opération
        if (request.code == 1) { // Recherche de jeu
            printf("\n\t[Je suis le serveur de recherche, je vais traiter votre demande pour le jeu: %s]\n", request.name);
            int index = getGameIndex(request.name);

            if (index == -1) {
                printf("\tDésolé, le jeu %s n'est pas trouvé dans notre base de données.\n", request.name);
                break;
            } else {
                printf("\t%s : ce jeu est bien disponible pour le téléchargement.\n", request.name);

                // Simule une demande de téléchargement utilisateur
                printf("\tTélécharger ? (o/n)\n=> ");
                char resp;
                scanf(" %c", &resp);

                printf("\tTéléchargement rapide...\n");

                if (resp == 'o' || resp == 'O') {
                    if (downloadingGame(index, request.name) != 0) {
                        printf("Erreur lors du téléchargement de %s.\n", request.name);
                        return EXIT_FAILURE;
                    }
                } else {
                    printf("\t%s ne sera pas téléchargé.\n", request.name);
                }
            }
        }
    }

    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    // Salutations (plutôt pour déboguage, car elles peuvent déborder)
    printf("\n\t[Je suis serveur de recherche, j'ai terminé.]\n");
    return EXIT_SUCCESS;
}
