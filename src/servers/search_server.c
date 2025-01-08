// search_server.c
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
    int fd_input = open(SEARCH_SERV_INPUT, O_RDONLY);
    if (fd_input < 0) {
        perror("Ouverture du pipe d'entrée SearchServ échouée");
        exit(EXIT_FAILURE);
    }

    int fd_output = open(SEARCH_SERV_OUTPUT, O_WRONLY);
    if (fd_output < 0) {
        perror("Ouverture du pipe de sortie SearchServ échouée");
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

    printf("[SearchServ] Démarré et prêt à recevoir des demandes.\n");

    while (1) {
        OpRequest request;
        ssize_t bytes_read = read(fd_input, &request, sizeof(OpRequest));
        if (bytes_read <= 0) {
            // Erreur ou pipe fermé
            break;
        }

        printf("[SearchServ] Reçu une demande de recherche pour le jeu : %s\n", request.name);

        OpResponse response;
        memset(&response, 0, sizeof(OpResponse));

        // Opération instantanée
        int index = getGameIndex(request.name);
        if (index == -1) {
            response.result = -1;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' n'est pas disponible.", request.name);
        } else {
            response.result = 0;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' est disponible.", request.name);
        }

        // Envoyer la réponse
        if (write(fd_output, &response, sizeof(OpResponse)) == -1) {
            perror("Écriture dans le pipe de sortie SearchServ échouée");
        }

        printf("[SearchServ] Réponse envoyée pour le jeu : %s\n", request.name);
    }

    // Détacher de la mémoire partagée
    shmdt(globMem);

    close(fd_input);
    close(fd_output);

    printf("[SearchServ] Terminé.\n");
    return 0;
}
