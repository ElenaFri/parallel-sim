// list_server.c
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

// Fonction pour obtenir la liste des jeux
void getGameList(char* buffer, size_t buffer_size) {
    buffer[0] = '\0';
    for (int i = 0; i < GAMES_NB; i++) {
        if (strlen(globMem->games[i].name) > 0) {
            char game_info[256];
            snprintf(game_info, sizeof(game_info), "%s - %s - %.2f Mio\n",
                     globMem->games[i].name,
                     statusToString(globMem->gameStatuses[i]),
                     globMem->games[i].size);
            strncat(buffer, game_info, buffer_size - strlen(buffer) - 1);
        }
    }
}

int main() {
    // Ouvrir les pipes d'entrée et de sortie
    int fd_input = open(LIST_SERV_INPUT, O_RDONLY);
    if (fd_input < 0) {
        perror("Ouverture du pipe d'entrée ListServ échouée");
        exit(EXIT_FAILURE);
    }

    int fd_output = open(LIST_SERV_OUTPUT, O_WRONLY);
    if (fd_output < 0) {
        perror("Ouverture du pipe de sortie ListServ échouée");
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

    printf("[ListServ] Démarré et prêt à recevoir des demandes.\n");

    while (1) {
        OpRequest request;
        ssize_t bytes_read = read(fd_input, &request, sizeof(OpRequest));
        if (bytes_read <= 0) {
            // Erreur ou pipe fermé
            break;
        }

        printf("[ListServ] Reçu une demande d'affichage de la liste des jeux.\n");

        OpResponse response;
        memset(&response, 0, sizeof(OpResponse));

        // Simuler le temps de traitement
        sleep(1); // 1 seconde comme spécifié

        // Obtenir la liste des jeux
        char list[1024];
        getGameList(list, sizeof(list));

        if (strlen(list) == 0) {
            snprintf(response.message, sizeof(response.message), "Aucun jeu disponible.");
        } else {
            snprintf(response.message, sizeof(response.message), "%s", list);
        }

        response.result = 0; // Succès

        // Envoyer la réponse
        if (write(fd_output, &response, sizeof(OpResponse)) == -1) {
            perror("Écriture dans le pipe de sortie ListServ échouée");
        }

        printf("[ListServ] Réponse envoyée.\n");
    }

    // Détacher de la mémoire partagée
    shmdt(globMem);

    close(fd_input);
    close(fd_output);

    printf("[ListServ] Terminé.\n");
    return 0;
}
