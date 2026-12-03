#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <pthread.h>
#include <unistd.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"
#include "protocol.h"



// Structure pour passer la requête à un thread
typedef struct {
    OpRequest request;
} ThreadData;

// Fonction qui gère la suppression d'un jeu dans un thread
void* handleDeleteRequest(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    OpRequest request = data->request;
    free(data); // Libération de la mémoire allouée pour le thread

    // Suppression d'un jeu spécifique
    if (request.code == 4) { // Supprimer un jeu spécifique
        char message[1024];
        snprintf(message, sizeof(message), "\n\t[Je suis le serveur de suppression, je vais supprimer %s, comme vous l'aviez demandé.]\n", request.name);
        sendToMainServer(&globMem->clients[request.index_client], message, 3);

        // Temporisation demandée
        fflush(stdout); 
        sleep(2);

        int i = getGameIndex(request.name);
        if (i < 0) {
            snprintf(message, sizeof(message), "\n\t%s ne figure pas dans notre base de données.\n", request.name);
            sendToMainServer(&globMem->clients[request.index_client], message, 3);
            sendToMainServer(&globMem->clients[request.index_client], "fin", 3);
            return NULL;
        }

        if (globMem->clients[request.index_client].gameStatuses[i] != OP_READY) {
            snprintf(message, sizeof(message), "\n\t%s n'a pas encore été téléchargé, rien à supprimer.\n", request.name);
            sendToMainServer(&globMem->clients[request.index_client], message, 3);
            sendToMainServer(&globMem->clients[request.index_client], "fin", 3);
            return NULL;
        }

        removeDownloadedGame(&globMem->clients[request.index_client], i);

        snprintf(message, sizeof(message), "\tLe code de %s a été supprimé avec succès.\n", request.name);
        sendToMainServer(&globMem->clients[request.index_client], message, 3);

        snprintf(message, sizeof(message), "\n\t[Je suis le serveur de suppression, j'ai terminé mais je reste en standby.]\n");
        sendToMainServer(&globMem->clients[request.index_client], message, 3);

        // Fin de l'opération
        sendToMainServer(&globMem->clients[request.index_client], "fin", 3);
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

        if (pthread_create(&thread, NULL, handleDeleteRequest, (void*)data) != 0) {
            perror("Erreur lors de la création du thread");
            free(data);
            continue;
        }

        // Détacher le thread pour qu'il s'exécute indépendamment
        pthread_detach(thread);
    }

    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_SUCCESS;
}
