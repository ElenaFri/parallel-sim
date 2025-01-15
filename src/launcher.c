#include "launcher.h"

#define MAX_OPPONENTS 5
#define MAX_SESSION_LENGTH 10

Player* myself = NULL;
Player** opponents = NULL;
Session* sessions = NULL;
int session_count = 0;

// Sort, en utilisant la fonction précédente
void quit() {
	freePlayer(myself);
	free(myself);
	myself = NULL;
	opponentsQuit();
}


// Libère toutes les parties
void freeAllSessions() {
		if (sessions == NULL) {
					return;
		}

		free(sessions);
		sessions = NULL;
}

// Obtient et enregistre le résultat d'une partie
void obtainScore() {
		int winner = rand() %2; // Si 0, c'est le joueur qui gagne, si 1, son adversaire
		sessions[session_count-1].winner = winner;
		// modifier les paramètres des joueurs
}



// Initialise un joueur lambda
void initPlayer(Player* player, char* newName) {
    if (player == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour le joueur.\n");
        exit(-1);
    }

    strncpy(player->name, newName, sizeof(player->name) - 1);
    player->name[sizeof(player->name) - 1] = '\0';

    player->games = malloc(sizeof(Game) * GAMES_NB);
    player->scores = malloc(sizeof(bool) * GAMES_NB);

    if (player->games == NULL || player->scores == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour les jeux ou les scores du joueur.\n");
        freePlayer(player);
        exit(-1);
    }
}

// Initialise ses adversaires
void initOpponents() {
    char* peopleOnServer[MAX_OPPONENTS] = {
        "Capitaine Haddock",
        "Professeur Tournesol",
        "Milou",
        "Bianca Castafiore",
        "Dupont et Dupond"
    };

    opponents = calloc(MAX_OPPONENTS, sizeof(Player));

    for (int i = 0; i < MAX_OPPONENTS; i++) {
        opponents[i] = malloc(sizeof(Player));
        if (opponents[i] == NULL) {
            fprintf(stderr, "Erreur d'allocation de mémoire pour l'adversaire %d.\n", i);
            for (int j = 0; j < i; j++) {
                freePlayer(opponents[j]);
            }
            free(opponents);
            exit(-1);
        }
        initPlayer(opponents[i], peopleOnServer[i]);
    }
}

// Affiche les joueurs disponibles
void listOpponents(client* clt, int numServeur) {
    for (int i = 0; i < MAX_OPPONENTS; i++) {
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "-\n\t- %s", opponents[i]->name);
        sendToMainServer(clt, buffer, numServeur);
        if (i < MAX_OPPONENTS - 1) {
            sendToMainServer(clt, "-, ", numServeur);
        }
    }
    sendToMainServer(clt, "-.\n", numServeur);
}

// S'initialiser soit-même, en utilisant la fonction précédente -> variable globale 'me'
void enterServer(client* clt, int numServeur) {
    myself = malloc(sizeof(Player));
    if (myself == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour 'myself'.\n");
        exit(-1);
    }
    initPlayer(myself, clt->pseudo);
    char message[256];
    sprintf(message, "-\n\tBIENVENUE, %s !\n", clt->pseudo);
    sendToMainServer(clt, message, numServeur);

    initOpponents();
    sendToMainServer(clt, "-\tSONT ÉGALEMENT SUR LE SERVEUR :", numServeur);
    listOpponents(clt, numServeur);
    sendToMainServer(clt, "-\n", numServeur);
}

// Libérer la mémoire allouée pour un joueur
void freePlayer(Player* player) {
    if (player == NULL) {
        return;
    }

    if (player->games != NULL) {
        free(player->games);
        player->games = NULL;
    }

    if (player->scores != NULL) {
        free(player->scores);
        player->scores = NULL;
    }
}

// Libère le tableau des adversaires
void opponentsQuit() {
    if (opponents == NULL) {
        return;
    }

    for (int i = 0; i < MAX_OPPONENTS; i++) {
        freePlayer(opponents[i]);
        free(opponents[i]);
    }

    free(opponents);
    opponents = NULL;
}

// Choisit un adversaire parmi ceux disponibles
int chooseOpponent(client* clt, int numServeur) {
    int opponent_no = rand() % MAX_OPPONENTS;
    sendToMainServer(clt, "-\tVotre adversaire sera tiré au sort... ", numServeur);
    fflush(stdout);
    sleep(3);
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "-C'est %s.\n", opponents[opponent_no]->name);
    sendToMainServer(clt, buffer, numServeur);
    return opponent_no;
}

// Crée une nouvelle session
void initSession(client* clt, int numServeur, char* game, char* player2) {
    if (game == NULL) {
        sendToMainServer(clt, "Erreur : un argument NULL détecté.\n", numServeur);
        return;
    }

    if (session_count >= MAX_SESSION_LENGTH) {
        sendToMainServer(clt, "-\tDésolé, vous avez épuisé votre limite de jeux.\n", numServeur);
        freeAllSessions();
        return;
    }

    if (sessions == NULL) {
        sessions = calloc(MAX_SESSION_LENGTH, sizeof(Session));
        if (sessions == NULL) {
            sendToMainServer(clt, "-Erreur d'allocation de mémoire pour les sessions.\n", numServeur);
            return;
        }
    }

    strncpy(sessions[session_count].game, game, sizeof(sessions[session_count].game) - 1);
    sessions[session_count].game[sizeof(sessions[session_count].game) - 1] = '\0';
    strncpy(sessions[session_count].me, clt->pseudo, sizeof(sessions[session_count].me) - 1);
    sessions[session_count].me[sizeof(sessions[session_count].me) - 1] = '\0';

    if (player2 == NULL) {
        strncpy(sessions[session_count].player2, "L'ordinateur", sizeof(sessions[session_count].player2) - 1);
    } else {
        strncpy(sessions[session_count].player2, player2, sizeof(sessions[session_count].player2) - 1);
    }
    sessions[session_count].player2[sizeof(sessions[session_count].player2) - 1] = '\0';
    sessions[session_count].winner = -1;

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "-\t%s vous défie !\n", sessions[session_count].player2);
    sendToMainServer(clt, buffer, numServeur);
    session_count++;
}

// Affiche le résultat d'une partie
void viewScore(client* clt, int numServeur) {
    int winner = sessions[session_count - 1].winner;
    if (winner != -1) {
        sendToMainServer(clt, "-========GAME OVER\n", numServeur);
        char buffer[256];
        if (winner == 0) {
            snprintf(buffer, sizeof(buffer), "-\t%s, vous avez gagné contre %s !\n", sessions[session_count - 1].me, sessions[session_count - 1].player2);
        } else {
            snprintf(buffer, sizeof(buffer), "-\t%s vous a battu, %s.\n", sessions[session_count - 1].player2, sessions[session_count - 1].me);
        }
        sendToMainServer(clt, buffer, numServeur);
    } else {
        sendToMainServer(clt, "-Erreur : pas de résultat pour ce jeu.\n", numServeur);
    }
    sendToMainServer(clt, "-\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n", numServeur);
}

// Affiche le résultat de toutes les parties enregistrées
void viewHistory(client* clt, int numServeur) {
    if (session_count == 0) {
        sendToMainServer(clt, "-\nAucune partie à afficher.\n", numServeur);
        return;
    }

    sendToMainServer(clt, "-\n\tHistorique des parties :\n", numServeur);
    sendToMainServer(clt, "-| No. | Jeu                       | Adversaire               | Gagnant   \n", numServeur);
    sendToMainServer(clt, "--------------------------------------------------------------------------\n", numServeur);

    for (int i = 0; i < session_count; i++) {
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "-| %3d | %-25s | %-25s | ", i + 1, sessions[i].game, sessions[i].player2);
        sendToMainServer(clt, buffer, numServeur);

        if (sessions[i].winner == 0) {
            snprintf(buffer, sizeof(buffer), "-%-10s \n", sessions[i].me);
        } else if (sessions[i].winner == 1) {
            snprintf(buffer, sizeof(buffer), "-%-10s \n", sessions[i].player2);
        }
        sendToMainServer(clt, buffer, numServeur);
    }
}
