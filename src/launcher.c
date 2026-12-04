#include "launcher.h"

#define MAX_OPPONENTS 5

Player* myself = NULL;
Player** opponents = NULL;

// Sort, en utilisant la fonction précédente
void quit() {
	freePlayer(myself);
	free(myself);
	myself = NULL;
	opponentsQuit();
}


// Libère l'historique des parties d'un client
void freeAllSessions(client* clt) {
    if (clt == NULL) {
        return;
    }
    memset(clt->sessions, 0, sizeof(clt->sessions));
    clt->session_count = 0;
}

// Obtient et enregistre le résultat d'une partie
void obtainScore(client* clt) {
    if (clt == NULL || clt->session_count <= 0 || clt->session_count > MAX_SESSION_LENGTH) {
        return;
    }
    clt->sessions[clt->session_count - 1].winner = rand() % 2;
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

// Renvoie 1 si le nom désigne plusieurs personnes (ex. "Dupont et Dupond"),
// pour accorder les verbes au pluriel
static int isPluralName(const char* name) {
    return name != NULL && strstr(name, " et ") != NULL;
}

// Choisit un adversaire parmi ceux disponibles
int chooseOpponent(client* clt, int numServeur, char* name, size_t name_capacity) {
    static const char* people[MAX_OPPONENTS] = {
        "Capitaine Haddock",
        "Professeur Tournesol",
        "Milou",
        "Bianca Castafiore",
        "Dupont et Dupond"
    };
    if (clt == NULL || name == NULL || name_capacity == 0) {
        return -1;
    }

    int opponent_no = rand() % MAX_OPPONENTS;
    sendToMainServer(clt, "-\tVotre adversaire sera tiré au sort... ", numServeur);
    sleep(3);
    snprintf(name, name_capacity, "%s", people[opponent_no]);
    char buffer[256];
    snprintf(buffer, sizeof(buffer), isPluralName(name) ? "-Ce sont %s.\n" : "-C'est %s.\n", name);
    sendToMainServer(clt, buffer, numServeur);
    return opponent_no;
}

// Crée une nouvelle session dans l'historique du client
int initSession(client* clt, int numServeur, char* game, char* player2) {
    if (clt == NULL || game == NULL) {
        sendToMainServer(clt, "Erreur : un argument NULL détecté.\n", numServeur);
        return -1;
    }

    if (clt->session_count < 0 || clt->session_count >= MAX_SESSION_LENGTH) {
        sendToMainServer(clt, "-\tDésolé, vous avez épuisé votre limite de jeux.\n", numServeur);
        return -1;
    }

    Session* session = &clt->sessions[clt->session_count];
    memset(session, 0, sizeof(*session));
    snprintf(session->game, sizeof(session->game), "%s", game);
    snprintf(session->me, sizeof(session->me), "%s", clt->pseudo);
    snprintf(session->player2, sizeof(session->player2), "%s",
             player2 == NULL ? "L'ordinateur" : player2);
    session->winner = -1;

    char buffer[256];
    snprintf(buffer, sizeof(buffer), isPluralName(session->player2)
                  ? "-\t%s vous défient !\n" : "-\t%s vous défie !\n", session->player2);
    sendToMainServer(clt, buffer, numServeur);
    clt->session_count++;
    return 0;
}

// Affiche le résultat d'une partie
void viewScore(client* clt, int numServeur) {
    if (clt == NULL || clt->session_count <= 0 || clt->session_count > MAX_SESSION_LENGTH) {
        sendToMainServer(clt, "-Erreur : pas de partie à afficher.\n", numServeur);
        return;
    }

    Session* session = &clt->sessions[clt->session_count - 1];
    if (session->winner != -1) {
        sendToMainServer(clt, "-========GAME OVER\n", numServeur);
        char buffer[256];
        if (session->winner == 0) {
            snprintf(buffer, sizeof(buffer), "-\t%s, vous avez gagné contre %s !\n", session->me, session->player2);
        } else {
            snprintf(buffer, sizeof(buffer), isPluralName(session->player2)
                  ? "-\t%s vous ont battu, %s.\n" : "-\t%s vous a battu, %s.\n",
                  session->player2, session->me);
        }
        sendToMainServer(clt, buffer, numServeur);
    } else {
        sendToMainServer(clt, "-Erreur : pas de résultat pour ce jeu.\n", numServeur);
    }
    sendToMainServer(clt, "-\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n", numServeur);
}

// Affiche le résultat de toutes les parties enregistrées pour un client
void viewHistory(client* clt, int numServeur) {
    if (clt == NULL || clt->session_count == 0) {
        sendToMainServer(clt, "-\nAucune partie à afficher.\n", numServeur);
        return;
    }

    sendToMainServer(clt, "-\n\tHistorique des parties :\n", numServeur);
    sendToMainServer(clt, "-| No. | Jeu                       | Adversaire               | Gagnant   \n", numServeur);
    sendToMainServer(clt, "--------------------------------------------------------------------------\n", numServeur);

    for (int i = 0; i < clt->session_count; i++) {
        Session* session = &clt->sessions[i];
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "-| %3d | %-25s | %-25s | ", i + 1, session->game, session->player2);
        sendToMainServer(clt, buffer, numServeur);

        if (session->winner == 0) {
            snprintf(buffer, sizeof(buffer), "-%-10s \n", session->me);
        } else if (session->winner == 1) {
            snprintf(buffer, sizeof(buffer), "-%-10s \n", session->player2);
        } else {
            snprintf(buffer, sizeof(buffer), "-%-10s \n", "En cours");
        }
        sendToMainServer(clt, buffer, numServeur);
    }
}
