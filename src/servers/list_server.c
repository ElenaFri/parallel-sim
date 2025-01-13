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

// Structure pour passer les données au thread
typedef struct {
    OpRequest request; // Copie de la requête
} ThreadData;

// Fonction pour gérer une requête d'affichage dans un thread
void *handleDisplayRequest(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    OpRequest request = data->request;
    free(data); // Libère la mémoire allouée pour les données du thread

    if (request.code == 2) {
        // Début de traitement
        char message[1024];
        snprintf(message, sizeof(message), 
                 "\n\t[Serveur d'affichage traite la demande de liste des jeux.]\n"
                 "\n\tLecture de la base de données...\n");
        
        // Envoi du message initial
        sendToMainServer(&globMem->clients[request.index_client], message, 1);
        sleep(1); // Simuler la lecture de la base de données

        // Préparer l'affichage de l'en-tête
        snprintf(message, sizeof(message), 
                 "\tJeux disponibles sur le serveur :\n"
                 "| N° | Nom du jeu                | Statut                    | Taille     |\n"
                 " -------------------------------------------------------------------------\n");
        
        sendToMainServer(&globMem->clients[request.index_client], message, 1);

        // Parcourir la liste des jeux
        for (int i = 0; i < GAMES_NB; i++) {
            if (globMem->games[i].size > 0.0) {
                snprintf(message, sizeof(message), 
                         "| %-2d | %-25s | %-25s | %-6.2f MiO |\n",
                         i + 1,
                         globMem->games[i].name,
                         statusToString(globMem->clients[request.index_client].gameStatuses[i]),
                         globMem->games[i].size);
                
                // Envoi des détails du jeu
                sendToMainServer(&globMem->clients[request.index_client], message, 1);
            }
        }

        // Fin de traitement
        snprintf(message, sizeof(message), "\n\t[Serveur d'affichage a terminé l'affichage des jeux.]\n");
        sendToMainServer(&globMem->clients[request.index_client], message, 1);

        // Affichage du menu
        snprintf(message, sizeof(message), "Menu : \n%s", viewMenuToString()); // Adaptez `viewMenuToString` à votre menu
        sendToMainServer(&globMem->clients[request.index_client], message, 1);
    }

    fflush(stdout);  // Ajouter fflush(stdout) avant la fin de la fonction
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
