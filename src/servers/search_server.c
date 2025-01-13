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





// Fonction pour gérer une requête dans un thread
void *handleRequest(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    OpRequest request = data->request;
    free(data); // Libère la mémoire allouée pour les données du thread

    // Construction du message à envoyer au client
    char message[512];  // Taille suffisante pour contenir le message combiné
    memset(message, 0, sizeof(message)); // Initialiser à 0

    if (request.code == 1) { // Rechercher le jeu
        // Créer le message combiné
        snprintf(message, sizeof(message),
                 "\n\t[Serveur de recherche traite la demande pour %s.]\n", request.name);
        
        int index = getGameIndex(request.name);

        if (index == -1) {
            // Ajouter à la chaîne si le jeu n'est pas trouvé
            strncat(message, "\n\tDésolé, ", sizeof(message) - strlen(message) - 1);
            strncat(message, request.name, sizeof(message) - strlen(message) - 1);
            strncat(message, " n'est pas dans notre base de données.\n", sizeof(message) - strlen(message) - 1);
        } else {
            // Ajouter à la chaîne si le jeu est trouvé
            strncat(message, "\n\t", sizeof(message) - strlen(message) - 1);
            strncat(message, request.name, sizeof(message) - strlen(message) - 1);
            strncat(message, " est disponible pour téléchargement.\n", sizeof(message) - strlen(message) - 1);
            strncat(message, "\tTéléchargement rapide...\n", sizeof(message) - strlen(message) - 1);

            if (downloadingGame(index, request.name, request.index_client) != 0) {
                strncat(message, "Erreur de téléchargement de ", sizeof(message) - strlen(message) - 1);
                strncat(message, request.name, sizeof(message) - strlen(message) - 1);
                strncat(message, ".\n", sizeof(message) - strlen(message) - 1);
            }
        }

        // Ajouter la fin de la requête
        strncat(message, "\n\t[Serveur de recherche a terminé la requête pour ", sizeof(message) - strlen(message) - 1);
        strncat(message, request.name, sizeof(message) - strlen(message) - 1);
        strncat(message, ".]\n", sizeof(message) - strlen(message) - 1);
        
        // Envoyer le message complet au client
        if (sendToMainServer(&globMem->clients[request.index_client], message, 1) != 0) {
            printf("Erreur lors de l'envoi du message au client.\n");
        }
    }

    // Envoyer "fin" après avoir terminé le traitement de la requête
    if (sendToMainServer(&globMem->clients[request.index_client], "fin", 1) != 0) {
        printf("Erreur lors de l'envoi de la commande 'fin' au client.\n");
    }

    return NULL;
}





// Fonction principale du serveur dédié
int main() {
    // Récupérer la mémoire partagée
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
        // Lire dans l'entrée standard (i.e. un pipe dupliqué)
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
        if (pthread_create(&thread, NULL, handleRequest, (void *)data) != 0) {
            perror("Erreur de création du thread");
            free(data);
            continue;
        }

        // Détacher le thread pour qu'il libère ses ressources automatiquement
        pthread_detach(thread);
    }

    // Détacher la mémoire partagée avant de sortir
    shmdt(globMem);
    return EXIT_SUCCESS;
}
