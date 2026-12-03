#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <pthread.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"
#include "protocol.h"


// Structure pour passer la requête à un thread
typedef struct {
    OpRequest request;
} ThreadData;

// Fonction qui traite une requête dans un thread
void* handleRequest(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    OpRequest request = data->request;
    free(data); 

    // Traitement de la requête
    if (request.code == 3) {
        // Début de traitement
        char message[1024];
        snprintf(message, sizeof(message), 
                 "\n\t[Je suis le serveur de téléchargement, je vais télécharger depuis %s.]\n", request.url);
        
        // Envoi du message initial
        sendToMainServer(&globMem->clients[request.index_client], message, 2);
        
        // Télécharger le jeu
        if (request.url[0] != '\0') {
            char newGame[25];
            if (gameNameFromUrl(request.url, newGame, sizeof(newGame)) != 0) {
                sendToMainServer(&globMem->clients[request.index_client], "URL invalide.\n", 2);
                sendToMainServer(&globMem->clients[request.index_client], "fin", 2);
                return NULL;
            }

            snprintf(message, sizeof(message), "\n\tUn nouveau jeu, %s sera téléchargé depuis %s.\n", newGame, request.url);
            sendToMainServer(&globMem->clients[request.index_client], message, 2);

            static pthread_mutex_t catalog_mutex = PTHREAD_MUTEX_INITIALIZER;
            pthread_mutex_lock(&catalog_mutex);
            int game_index = addGame(newGame, globMem);
            pthread_mutex_unlock(&catalog_mutex);
            if (game_index < 0) {
                sendToMainServer(&globMem->clients[request.index_client], "Impossible d'ajouter le jeu : catalogue plein.\n", 2);
                sendToMainServer(&globMem->clients[request.index_client], "fin", 2);
                return NULL;
            }

            if (downloadingGame(game_index, newGame, request.index_client, 2) != 0) {
                sendToMainServer(&globMem->clients[request.index_client], "Échec du téléchargement.\n", 2);
            }
            sendToMainServer(&globMem->clients[request.index_client],
                "\n\t[Je suis le serveur de chargement, j'ai terminé mais je reste en standby.]\n", 2);
            sendToMainServer(&globMem->clients[request.index_client], "fin", 2);
        }
    }

    fflush(stdout);
    return NULL;
}


int main() {
    // Récupérer la variable d'environnement pour la mémoire partagée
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
        if (read_full(STDIN_FILENO, &request, sizeof(request)) != 1) {
            perror("Erreur lors de la lecture dans le pipe");
            break;
        }

        // Créer un thread pour chaque requête
        pthread_t thread;
        ThreadData* data = (ThreadData*)malloc(sizeof(ThreadData));
        data->request = request;

        if (pthread_create(&thread, NULL, handleRequest, (void*)data) != 0) {
            perror("Erreur lors de la création du thread");
            free(data);
            continue;
        }

        // Détacher le thread pour qu'il s'exécute indépendamment
        pthread_detach(thread);
    }

    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_FAILURE;
}
