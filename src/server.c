// server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "init.h"
#include "server.h"
#include "communication.h"
#include "common.h"

/* Fonction executeRequest envoie OpRequest au serveur dédié approprié via les pipes et reçoit OpResponse */
int executeRequest(OpRequest op) {
    int index = getGameIndex(op.name);

    if (index >= 0) {
        globMem->gameStatuses[index] = OP_PENDING;
    }

    OpResponse response;
    memset(&response, 0, sizeof(OpResponse));

    switch (op.code) {
        case 1: { // Recherche
            // Ouvrir le pipe d'entrée pour SearchServ
            int fd_input = open(SEARCH_SERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée SearchServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée SearchServ échouée");
                close(fd_input);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour SearchServ
            int fd_output = open(SEARCH_SERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie SearchServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie SearchServ échouée");
                close(fd_output);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                printf("\t%s est disponible.\n", op.name);
            } else {
                printf("\t%s n'est pas disponible.\n", op.name);
            }
            break;
        }
        case 2: { // Liste
            // Ouvrir le pipe d'entrée pour ListServ
            int fd_input = open(LIST_SERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée ListServ échouée");
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée ListServ échouée");
                close(fd_input);
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour ListServ
            int fd_output = open(LIST_SERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie ListServ échouée");
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie ListServ échouée");
                close(fd_output);
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                printf("\tListe des jeux disponibles et téléchargés :\n%s\n", response.message);
            } else {
                printf("\tErreur lors de l'affichage de la liste des jeux.\n");
            }
            break;
        }
        case 3: { // Ajout
            // Ouvrir le pipe d'entrée pour JeuServ
            int fd_input = open(JEUSERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée JeuServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée JeuServ échouée");
                close(fd_input);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour JeuServ
            int fd_output = open(JEUSERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie JeuServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie JeuServ échouée");
                close(fd_output);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                globMem->games[index].size = response.size;
                globMem->gameStatuses[index] = OP_READY;
                printf("\t%s téléchargé avec succès. Taille : %.2f Mio\n", op.name, response.size);
            } else {
                printf("\tErreur lors du téléchargement de %s.\n", op.name);
                globMem->gameStatuses[index] = OP_FAILED;
            }
            break;
        }
        case 4: { // Suppression
            // Ouvrir le pipe d'entrée pour DelServ
            int fd_input = open(DEL_SERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée DelServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée DelServ échouée");
                close(fd_input);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour DelServ
            int fd_output = open(DEL_SERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie DelServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie DelServ échouée");
                close(fd_output);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                globMem->games[index].size = 0.0;
                globMem->gameStatuses[index] = OP_UNAVAILABLE;
                printf("\t%s a été supprimé avec succès.\n", op.name);
            } else {
                printf("\tErreur lors de la suppression de %s.\n", op.name);
                globMem->gameStatuses[index] = OP_FAILED;
            }
            break;
        }
        case 5: { // Lancer un jeu en solo
            // Ouvrir le pipe d'entrée pour PlaySoloServ
            int fd_input = open(PLAY_SOLO_SERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée PlaySoloServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée PlaySoloServ échouée");
                close(fd_input);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour PlaySoloServ
            int fd_output = open(PLAY_SOLO_SERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie PlaySoloServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie PlaySoloServ échouée");
                close(fd_output);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                printf("\tRésultat du jeu en solo : %s\n", response.message);
                globMem->gameStatuses[index] = OP_COMPLETE;
            } else {
                printf("\tErreur lors de la simulation du jeu en solo.\n");
                globMem->gameStatuses[index] = OP_FAILED;
            }
            break;
        }
        case 6: { // Lancer un jeu en mode combat
            // Ouvrir le pipe d'entrée pour PlayCombatServ
            int fd_input = open(PLAY_COMBAT_SERV_INPUT, O_WRONLY);
            if (fd_input < 0) {
                perror("Ouverture du pipe d'entrée PlayCombatServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Envoyer la demande
            if (write(fd_input, &op, sizeof(OpRequest)) == -1) {
                perror("Écriture dans le pipe d'entrée PlayCombatServ échouée");
                close(fd_input);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_input);

            // Ouvrir le pipe de sortie pour PlayCombatServ
            int fd_output = open(PLAY_COMBAT_SERV_OUTPUT, O_RDONLY);
            if (fd_output < 0) {
                perror("Ouverture du pipe de sortie PlayCombatServ échouée");
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            // Lire la réponse
            if (read(fd_output, &response, sizeof(OpResponse)) == -1) {
                perror("Lecture depuis le pipe de sortie PlayCombatServ échouée");
                close(fd_output);
                if (index >= 0) globMem->gameStatuses[index] = OP_FAILED;
                return -1;
            }
            close(fd_output);

            if (response.result == 0) {
                printf("\tRésultat du jeu en mode combat : %s\n", response.message);
                globMem->gameStatuses[index] = OP_COMPLETE;
            } else {
                printf("\tErreur lors du lancement du jeu en mode combat.\n");
                globMem->gameStatuses[index] = OP_FAILED;
            }
            break;
        }
        default:
            fprintf(stderr, "Code d'opération inconnu : %d\n", op.code);
            if (index >= 0) {
                globMem->gameStatuses[index] = OP_FAILED;
            }
            return -1;
    }

    return 0;
}
