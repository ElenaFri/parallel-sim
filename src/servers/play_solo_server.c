// play_solo_server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/shm.h>
#include <termios.h>
#include <ctype.h>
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

// Fonction pour attendre une pression de touche sans bloquer les autres processus
void wait_for_keypress() {
    printf("\n\tAppuyez sur une touche pour terminer le jeu.\n");
    // Désactiver le mode canonique et l'écho
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    getchar(); // Attendre une seule touche

    // Restaurer les paramètres du terminal
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

int main() {
    // Ouvrir les pipes d'entrée et de sortie
    int fd_input = open(PLAY_SOLO_SERV_INPUT, O_RDONLY);
    if (fd_input < 0) {
        perror("Ouverture du pipe d'entrée PlaySoloServ échouée");
        exit(EXIT_FAILURE);
    }

    int fd_output = open(PLAY_SOLO_SERV_OUTPUT, O_WRONLY);
    if (fd_output < 0) {
        perror("Ouverture du pipe de sortie PlaySoloServ échouée");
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

    printf("[PlaySoloServ] Démarré et prêt à recevoir des demandes.\n");

    while (1) {
        OpRequest request;
        ssize_t bytes_read = read(fd_input, &request, sizeof(OpRequest));
        if (bytes_read <= 0) {
            // Erreur ou pipe fermé
            break;
        }

        printf("[PlaySoloServ] Reçu une demande de lancement en solo pour le jeu : %s\n", request.name);

        OpResponse response;
        memset(&response, 0, sizeof(OpResponse));

        int index = getGameIndex(request.name);
        if (index == -1 || globMem->games[index].code == NULL) {
            response.result = -1;
            snprintf(response.message, sizeof(response.message), "Le jeu '%s' n'est pas disponible pour le lancement en solo.", request.name);
        } else {
            // Simuler le lancement du jeu
            printf("[PlaySoloServ] Lancement du jeu '%s' en solo...\n", request.name);
            // Simuler le chargement et attendre la saisie utilisateur
            wait_for_keypress();

            // Simuler la détermination d'un gagnant
            int gagnant = rand() % 2; // 0 pour Serveur, 1 pour Joueur
            if (gagnant == 0) {
                snprintf(response.message, sizeof(response.message), "Serveur a gagné.");
            } else {
                snprintf(response.message, sizeof(response.message), "Joueur a gagné.");
            }
            response.result = 0; // Succès
        }

        // Envoyer la réponse
        if (write(fd_output, &response, sizeof(OpResponse)) == -1) {
            perror("Écriture dans le pipe de sortie PlaySoloServ échouée");
        }

        printf("[PlaySoloServ] Réponse envoyée pour le jeu : %s\n", request.name);
    }

    // Détacher de la mémoire partagée
    shmdt(globMem);

    close(fd_input);
    close(fd_output);

    printf("[PlaySoloServ] Terminé.\n");
    return 0;
}
