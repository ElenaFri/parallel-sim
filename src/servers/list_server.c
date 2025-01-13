#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/shm.h>
#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"

// Déclaration de la mémoire partagée comme variable globale
Memory *globMem;

// Structure pour passer les données au thread
typedef struct {
    OpRequest request; // Copie de la requête
} ThreadData;

// Fonction pour gérer une requête d'affichage dans un thread
void *handleDisplayRequest(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    OpRequest request = data->request;
    free(data); // Libère la mémoire allouée pour les données du thread

    if (request.code == 2) { // Afficher les jeux disponibles
        printf("\n\t[Serveur d'affichage traite la demande de liste des jeux.]\n");

        // Simuler la lecture de la base de données
        printf("\n\tLecture de la base de données...\n");
        sleep(1);

        // Afficher l'en-tête
        printf("\tJeux disponibles sur le serveur :\n");
        printf("| N° | Nom du jeu                | Statut                    | Taille     |\n");
        printf(" -------------------------------------------------------------------------\n");

        // Parcourir la liste des jeux
        int gamesDownloaded = 0;
        for (int i = 0; i < GAMES_NB; i++) {
            if (globMem->games[i].size > 0.0) {
                if (globMem->games[i].code != NULL) {
                    gamesDownloaded++;
                }

                // Afficher les détails de chaque jeu
                printf("| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
                       i + 1,
                       globMem->games[i].name,
                       statusToString(globMem->gameStatuses[i]),
                       globMem->games[i].size);
            }
        }

        printf("\n\t[Serveur d'affichage a terminé l'affichage des jeux.]\n");

        // Afficher le menu
        viewMenu();
        printf("\r\t");
        fflush(stdout);
    }

    return NULL;
}

// Fonction principale
int main() {
    // Récupérer la variable d'environnement pour la mémoire partagée
    char *shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "ID de mémoire partagée introuvable dans la variable d'environnement.\n");
        return EXIT_FAILURE;
    }

    int shmid = atoi(shm_id_str);
    globMem = shmat(shmid, NULL, 0); // Attacher la mémoire partagée
    if (globMem == (Memory *)-1) {
        perror("Erreur de shmat");
        return EXIT_FAILURE;
    }

    // Boucle principale
    OpRequest request;
    memset(&request, 0, sizeof(OpRequest));
    while (1) {
        // Lire dans l'entrée standard (i.e., un pipe dupliqué)
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
            perror("Erreur lors de la lecture dans le pipe");
            break;
        }

        // Allouer de la mémoire pour les données du thread
        ThreadData *data = malloc(sizeof(ThreadData));
        if (data == NULL) {
            perror("Erreur d'allocation mémoire pour le thread");
            continue;
        }
        data->request = request;

        // Créer un thread pour gérer la requête
        pthread_t thread;
        if (pthread_create(&thread, NULL, handleDisplayRequest, (void *)data) != 0) {
            perror("Erreur de création du thread");
            free(data);
            continue;
        }

        // Détacher le thread pour qu'il libère ses ressources automatiquement
        pthread_detach(thread);
    }

    // Nettoyage de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_SUCCESS;
}
