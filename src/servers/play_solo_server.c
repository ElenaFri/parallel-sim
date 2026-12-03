#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"
#include "protocol.h"



// Structure pour passer la requête à un thread
typedef struct {
    OpRequest request;
} ThreadData;

// Fonction qui gère le mode solo dans un thread
void* handleSoloGameRequest(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    OpRequest request = data->request;
    free(data); // Libération de la mémoire allouée pour le thread

    if (request.code == 5) { // Jouer contre l'ordinateur
        char message[1024];
        snprintf(message, sizeof(message), "\n\t[Je suis le serveur de lancement de jeux en mode solo.\n\t Vous allez jouer à %s contre l'ordinateur.]\n", request.name);
        sendToMainServer(&globMem->clients[request.index_client], message, 4);
        

        // Initialisation du jeu
        snprintf(message, sizeof(message), "\n========%s : MODE SOLO\n", request.name);
        sendToMainServer(&globMem->clients[request.index_client], message, 4);
        
        if (initSession(&globMem->clients[request.index_client], 4, request.name, NULL) != 0) {
            sendToMainServer(&globMem->clients[request.index_client], "fin", 4);
            return NULL;
        }
        for (int i = 0; i < 20; i++) {
            fflush(stdout);
            sleep(1); // 20 secondes au total, comme demandé par le CdC
            printf(".");
        }
        printf("\n");
        obtainScore(&globMem->clients[request.index_client]);
        viewScore(&globMem->clients[request.index_client], 4);

        snprintf(message, sizeof(message), "\n\t[Je suis le serveur de lancement de jeux, j'ai terminé mais je reste en standby.]\n");
        sendToMainServer(&globMem->clients[request.index_client], message, 4);
    }
    // Fin de l'opération
    sendToMainServer(&globMem->clients[request.index_client], "fin", 4);
    
    fflush(stdout); 
    return NULL;
}


int main() {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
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
        if (request.code == 5) { // Mode solo
            pthread_t thread;
            ThreadData* data = (ThreadData*)malloc(sizeof(ThreadData));
            data->request = request;

            if (pthread_create(&thread, NULL, handleSoloGameRequest, (void*)data) != 0) {
                perror("Erreur lors de la création du thread");
                free(data);
                continue;
            }

            // Détacher le thread pour qu'il s'exécute indépendamment
            pthread_detach(thread);
        }
    }

    // Détacher de la mémoire partagée avant de quitter
    shmdt(globMem);

    return EXIT_SUCCESS;
}
