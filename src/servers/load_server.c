#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/shm.h>
#include <pthread.h>

#include "launcher.h"
#include "server.h"
#include "game.h"
#include "init.h"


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
        if (request.url != NULL) {
            // Extraire le nom du jeu
            char newGame[25]; // tampon pour le nom du nouveau jeu
            char* start = strstr(request.url, "://"); // trouver "://"
            char* end = strchr(request.url, '.'); // trouver le premier point

            if (start != NULL) {
                start += 3; // Passer "://"
                
                size_t length;
                if (end != NULL) {
                    // Si le point existe
                    length = end - start;
                } else {
                    // S'il n'y a pas de point, aller jusqu'à la fin de la chaîne
                    length = strlen(start);
                }

                // Pour éviter l'overflow
                if (length >= sizeof(newGame)) {
                    length = sizeof(newGame) - 1;
                }

                strncpy(newGame, start, length);
                newGame[length] = '\0';
                newGame[0] = toupper(newGame[0]); // mettre la première lettre en majuscule
            } else {
                snprintf(message, sizeof(message), "URL invalide.\n");
                sendToMainServer(&globMem->clients[request.index_client], message, 2);
                fflush(stdout);
                return NULL;
            }

            snprintf(message, sizeof(message), "\n\tUn nouveau jeu, %s sera téléchargé depuis %s.\n", newGame, request.url);
            sendToMainServer(&globMem->clients[request.index_client], message, 2);
            
            addGame(newGame, globMem);
            int i = getGameIndex(newGame);
            downloadingGame(i, newGame, request.index_client, 2);
            globMem->clients[request.index_client].gameStatuses[i] = OP_READY;
            
            snprintf(message, sizeof(message), "\n\t[Je suis le serveur de chargement, j'ai terminé mais je reste en standby.]\n");
            sendToMainServer(&globMem->clients[request.index_client], message, 2);

            // Afficher le menu
            snprintf(message, sizeof(message), "Menu : \n%s", viewMenuToString()); // Adaptez `viewMenuToString` à votre menu
            sendToMainServer(&globMem->clients[request.index_client], message, 2);
        }
    }

    fflush(stdout);  // Ajouter fflush(stdout) avant la fin de la fonction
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
        if (read(STDIN_FILENO, &request, sizeof(OpRequest)) <= 0) {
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
