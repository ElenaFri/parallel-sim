// del_server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/shm.h>
#include "game.h"
#include "init.h"
#include "communication.h"
#include "common.h"

Memory* globMem; // Mémoire partagée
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
    int fd_input = open(DEL_SERV_INPUT, O_RDONLY);
    if (fd_input < 0) {
        perror("Ouverture du pipe d'entrée DelServ échouée");
        exit(EXIT_FAILURE);
    }

    int fd_output = open(DEL_SERV_OUTPUT, O_WRONLY);
    if (fd_output < 0) {
        perror("Ouverture du pipe de sortie DelServ échouée");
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

    printf("[DelServ] Démarré et prêt à recevoir des demandes.\n");

    while (1) {
        OpRequest request;
        ssize_t bytes_read = read(fd_input, &request, sizeof(OpRequest));
        if (bytes_read <= 0) {
            // Erreur ou pipe fermé
            break;
        }

        printf("[DelServ] Reçu une demande de suppression pour le jeu : %s\n", request.name);

        OpResponse response;
        memset(&response, 0, sizeof(OpResponse));

        int index = getGameIndex(request.name);
        if (index == -1) {
            response.result = -1;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' n'est pas trouvé.", request.name);
        } else if (globMem->games[index].code == NULL) {
            response.result = -1;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' n'a pas été téléchargé.", request.name);
        } else {
            // Simuler la suppression
            printf("[DelServ] Suppression du code de '%s'...\n", request.name);
            sleep(2); // Temporisation de 2 secondes

            // Libérer le code
            free(globMem->games[index].code);
            globMem->games[index].code = NULL;
            globMem->gameStatuses[index] = OP_UNAVAILABLE;
            globMem->games[index].size = 0.0;

            response.result = 0;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' a été supprimé avec succès.", request.name);
        }

        // Envoyer la réponse
        if (write(fd_output, &response, sizeof(OpResponse)) == -1) {
            perror("Écriture dans le pipe de sortie DelServ échouée");
        }

        printf("[DelServ] Réponse envoyée pour le jeu : %s\n", request.name);
    }

    // Détacher de la mémoire partagée
    shmdt(globMem);

    close(fd_input);
    close(fd_output);

    printf("[DelServ] Terminé.\n");
    return 0;
}
