// load_server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "game.h"
#include "init.h"
#include "communication.h"
#include "common.h"

extern Memory* globMem; // Mémoire partagée
int shmid;

// Fonction pour obtenir l'index d'un jeu
int getGameIndex(char* name) {
    for (int i = 0; i < GAMES_NB; i++) {
        if (strcmp(globMem->games[i].name, name) == 0) {
            return i;
        }
    }
    return -1; // Non trouvé
}

int main() {
    // Ouvrir les pipes d'entrée et de sortie
    int fd_input = open(LOAD_SERV_INPUT, O_RDONLY);
    if (fd_input < 0) {
        perror("Ouverture du pipe d'entrée LoadServ échouée");
        exit(EXIT_FAILURE);
    }

    int fd_output = open(LOAD_SERV_OUTPUT, O_WRONLY);
    if (fd_output < 0) {
        perror("Ouverture du pipe de sortie LoadServ échouée");
        close(fd_input);
        exit(EXIT_FAILURE);
    }

    // Obtenir shmid depuis la variable d'environnement
    char* shm_id_str = getenv("SHM_ID");
    if (shm_id_str == NULL) {
        fprintf(stderr, "ID de mémoire partagée non trouvé dans la variable d'environnement.\n");
        close(fd_input);
        close(fd_output);
        exit(EXIT_FAILURE);
    }
    shmid = atoi(shm_id_str);

    // Attacher à la mémoire partagée
    globMem = shmat(shmid, NULL, 0);
    if (globMem == (Memory*) -1) {
        perror("shmat échoué");
        close(fd_input);
        close(fd_output);
        exit(EXIT_FAILURE);
    }

    printf("[LoadServ] Démarré et prêt à recevoir des demandes d'ajout.\n");

    while (1) {
        OpRequest request;
        ssize_t bytes_read = read(fd_input, &request, sizeof(OpRequest));
        if (bytes_read <= 0) {
            // Erreur ou pipe fermé
            break;
        }

        printf("[LoadServ] Reçu une demande d'ajout pour le jeu : %s depuis %s\n", request.name, request.url);

        OpResponse response;
        memset(&response, 0, sizeof(OpResponse));

        int index = getGameIndex(request.name);
        if (index != -1) {
            // Jeu existe déjà
            response.result = -1;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' existe déjà.", request.name);
        } else {
            // Trouver une case libre
            int i = 0;
            while (i < GAMES_NB && strlen(globMem->games[i].name) != 0) {
                i++;
            }
            if (i == GAMES_NB) {
                response.result = -1;
                snprintf(response.message, sizeof(response.message), "Limite de jeux atteinte. Impossible d'ajouter '%s'.", request.name);
            } else {
                // Ajouter le jeu
                strncpy(globMem->games[i].name, request.name, sizeof(globMem->games[i].name) - 1);
                globMem->games[i].name[sizeof(globMem->games[i].name) - 1] = '\0';
                globMem->games[i].code = NULL; // Non téléchargé
                globMem->games[i].size = (float)(rand() % 1000 + 1) + ((float)rand() / (float)RAND_MAX);
                globMem->gameStatuses[i] = OP_PENDING;
                globMem->operationCount++;
                printf("[LoadServ] Jeu '%s' ajouté à la base de données.\n", request.name);

                // Simuler le téléchargement
                printf("[LoadServ] Téléchargement de '%s' depuis %s...\n", request.name, request.url);
                sleep(10); // Simuler 10 secondes

                // Simuler le téléchargement en remplissant le code avec '*'
                int sizeInInt = (int)globMem->games[i].size;
                globMem->games[i].code = malloc(sizeInInt + 1);
                if (globMem->games[i].code != NULL) {
                    for (int j = 0; j < sizeInInt; j++) {
                        globMem->games[i].code[j] = '*';
                    }
                    globMem->games[i].code[sizeInInt] = '\0';
                } else {
                    perror("[LoadServ] Erreur d'allocation de mémoire pour le code du jeu.");
                    globMem->gameStatuses[i] = OP_FAILED;
                    response.result = -1;
                    snprintf(response.message, sizeof(response.message), "Erreur lors du téléchargement de '%s'.", request.name);
                    continue;
                }

                globMem->gameStatuses[i] = OP_READY;
                response.result = 0;
                response.size = globMem->games[i].size;
                snprintf(response.message, sizeof(response.message), "Taille du jeu téléchargé : %.2f Mio", globMem->games[i].size);
                printf("[LoadServ] Téléchargement de '%s' terminé.\n", request.name);
            }
        }

        // Envoyer la réponse
        if (write(fd_output, &response, sizeof(OpResponse)) == -1) {
            perror("Écriture dans le pipe de sortie LoadServ échouée");
        }

        printf("[LoadServ] Réponse envoyée pour le jeu : %s\n", request.name);
    }

    // Détacher de la mémoire partagée
    shmdt(globMem);

    close(fd_input);
    close(fd_output);

    printf("[LoadServ] Terminé.\n");
    return 0;
}
