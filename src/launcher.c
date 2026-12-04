#include "launcher.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_OPPONENTS 5
#define MAX_SESSION_LENGTH 10

Player* myself = NULL;
Player** opponents = NULL;
Session* sessions = NULL;
int session_count = 0;

// Initialise un joueur lambda
void initPlayer(Player* player, const char* newName) {
    if (player == NULL || newName == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour le joueur.\n");
        exit(EXIT_FAILURE);
    }

    snprintf(player->name, sizeof(player->name), "%s", newName);

    player->games = calloc(GAMES_NB, sizeof(*player->games));
    player->scores = calloc(GAMES_NB, sizeof(*player->scores));

    if (player->games == NULL || player->scores == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour les jeux ou les scores du joueur.\n");
        freePlayer(player);
        exit(EXIT_FAILURE);
    }
}

// Initialise ses adversaires
// Renvoie le nom de l'adversaire d'index donné ; "L'ordinateur" hors bornes.
// La même liste sert à initialiser les adversaires et à décoder le code de sortie du fils.
const char* opponentName(int index) {
    static const char* people[MAX_OPPONENTS] = {
        "Capitaine Haddock",
        "Professeur Tournesol",
        "Milou",
        "Bianca Castafiore",
        "Dupont et Dupond"
    };
    if (index >= 0 && index < MAX_OPPONENTS) {
        return people[index];
    }
    return "L'ordinateur";
}

void initOpponents() {

    if (opponents != NULL) {
        opponentsQuit();
    }
    opponents = calloc(MAX_OPPONENTS, sizeof(*opponents));
    if (opponents == NULL) {
        fprintf(stderr, "Erreur d'allocation du tableau des adversaires.\n");
        return;
    }

    for (int i = 0; i < MAX_OPPONENTS; i++) {
        opponents[i] = malloc(sizeof(*opponents[i]));
        if (opponents[i] == NULL) {
            fprintf(stderr, "Erreur d'allocation de mémoire pour l'adversaire %d.\n", i);
            opponentsQuit();
            return;
        }
        initPlayer(opponents[i], opponentName(i));
    }
}

// Affiche les joueurs disponibles
void listOpponents() {
    if (opponents == NULL) {
        printf("\n\tAucun adversaire disponible.\n");
        return;
    }
    for (int i = 0; i < MAX_OPPONENTS; i++) {
        printf("\n\t- %s", opponents[i]->name);
        if (i < MAX_OPPONENTS - 1) {
            printf(", ");
        }
    }
    printf(".\n");
}

// S'initialiser soit-même, en utilisant la fonction précédente -> variable globale 'me'
void enterServer() {
    myself = malloc(sizeof(Player));
    if (myself == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour 'myself'.\n");
        exit(EXIT_FAILURE);
    }
    initPlayer(myself, "Tintin");
    printf("\n\tBIENVENUE, %s !\n", myself->name);
    initOpponents();
    printf("\tSONT ÉGALEMENT SUR LE SERVEUR :");
    listOpponents();
    printf("\n");
}

// Libère la mémoire allouée pour un joueur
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

// Sort, en utilisant la fonction précédente
void quit() {
    freePlayer(myself);
    free(myself);
    myself = NULL;
    opponentsQuit();
}

// Renvoie 1 si le nom désigne plusieurs personnes (ex. "Dupont et Dupond"),
// pour accorder les verbes au pluriel
static int isPluralName(const char* name) {
    return name != NULL && strstr(name, " et ") != NULL;
}

// Choisit un adversaire parmi ceux disponibles
// Renvoie l'adversaire dans le tableau, de 0 à MAX_OPPONENTS-1, ou -1 en cas d'erreur
int chooseOpponent() {
    if (opponents == NULL) {
        return -1;
    }
    int opponent_no = rand() % MAX_OPPONENTS;
    printf("\tVotre adversaire sera tiré au sort... ");
    fflush(stdout); // pour que les messages soient effectivement affichés l'un après l'autre
    sleep(3);
    printf(isPluralName(opponents[opponent_no]->name) ? "Ce sont %s.\n" : "C'est %s.\n",
           opponents[opponent_no]->name);
    return opponent_no;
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

// Crée une nouvelle session
void initSession(const char* game, const char* player2) {
    // Vérification des pointeurs
    if (game == NULL || myself == NULL) {
        fprintf(stderr, "Erreur : des arguments NULL détectés.\n");
        return;
    }

    if (session_count >= MAX_SESSION_LENGTH) {
        printf("\tLa limite d'historique est atteinte; l'historique précédent est réinitialisé.\n");
        freeAllSessions();
    }

    // Assurez-vous de n'allouer de la mémoire qu'une seule fois
    if (sessions == NULL) {
        sessions = calloc(MAX_SESSION_LENGTH, sizeof(Session));
        if (sessions == NULL) {
            fprintf(stderr, "Erreur d'allocation de mémoire pour les sessions.\n");
            return;
        }
    }

    // Copie sécurisée pour éviter les problèmes de truncation
    strncpy(sessions[session_count].game, game, sizeof(sessions[session_count].game) - 1);
    sessions[session_count].game[sizeof(sessions[session_count].game) - 1] = '\0';
    strncpy(sessions[session_count].me, myself->name, sizeof(sessions[session_count].me) - 1);
    sessions[session_count].me[sizeof(sessions[session_count].me) - 1] = '\0';

    if (player2 == NULL) {
        strncpy(sessions[session_count].player2, "L'ordinateur", sizeof(sessions[session_count].player2) - 1);
    } else {
        strncpy(sessions[session_count].player2, player2, sizeof(sessions[session_count].player2) - 1);
    }
    sessions[session_count].player2[sizeof(sessions[session_count].player2) - 1] = '\0';

    sessions[session_count].winner = -1;

    printf("\t%s vous %s ! ", sessions[session_count].player2,
           isPluralName(sessions[session_count].player2) ? "défient" : "défie");
    session_count++;
}

// Libère toutes les parties
void freeAllSessions() {
    free(sessions);
    sessions = NULL;
    session_count = 0;
}

// Obtient et enregistre le résultat d'une partie
void obtainScore() {
    if (sessions == NULL || session_count <= 0) {
        return;
    }
    int winner = rand() %2; // Si 0, c'est le joueur qui gagne, si 1, son adversaire
    sessions[session_count-1].winner = winner;
    // modifier les paramètres des joueurs
}

// Affiche le résultat d'une partie
void viewScore() {
    if (sessions == NULL || session_count <= 0) {
        printf("Erreur : aucune partie à afficher.\n");
        return;
    }
    int winner = sessions[session_count-1].winner;
    if(winner != -1) {
        printf("========GAME OVER\n");
        if(winner == 0) {
            printf("\t%s, vous avez gagné contre %s !\n", sessions[session_count-1].me, sessions[session_count-1].player2);
        } else {
            printf("\t%s vous %s battu, %s.\n", sessions[session_count-1].player2,
                   isPluralName(sessions[session_count-1].player2) ? "ont" : "a",
                   sessions[session_count-1].me);
        }
    } else {
        printf("Erreur : pas de résultat pour ce jeu.\n");
    }
    printf("\tN'hésitez pas à rejouer si le coeur vous en dit ;-)\n");
}

// Affiche le résultat de toutes les parties enregistrées
void viewHistory() {
    if (session_count == 0) {
        printf("\nAucune partie à afficher.\n");
        return;
    }

    printf("\n\tHistorique des parties :\n");
    printf("| %3s | %-25s | %-25s | %-10s \n", "No.", "Jeu", "Adversaire", "Gagnant");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < session_count; i++) {
        printf("| %3d | %-25s | %-25s | ", i + 1, sessions[i].game, sessions[i].player2);

        if (sessions[i].winner == 0) {
            printf("%-10s \n", sessions[i].me);
        } else if (sessions[i].winner == 1) {
            printf("%-10s \n", sessions[i].player2);
        }
    }
}

// Simule un jeu sans adversaire
// Renvoie le code de sortie à transmettre au père : 10 + vainqueur
// (10 = "L'ordinateur", l'adversaire d'index 5 ; vainqueur : 0 le joueur, 1 l'adversaire)
int playSolo(const char* name) {
    printf("\n========%s : MODE SOLO\n", name);
    int previousSessionCount = session_count;
    initSession(name, NULL);
    if (session_count == previousSessionCount) {
        return -1; // la session n'a pas pu être créée
    }
    for (int i = 0; i < 20; i++) {
        fflush(stdout);
        sleep(1); // 20 secondes au total, comme demandé par le CdC
        printf(".");
    }
    printf("\n");
    obtainScore();
    viewScore();
    return 10 + sessions[session_count - 1].winner;
}

// Charge le jeu en mémoire et le lance en interaction avec un autre joueur
// Renvoie le code de sortie à transmettre au père : 2 * index adversaire + vainqueur
int playCombat(const char* name) {
    printf("\n========%s : MODE COMBAT\n", name);
    int opponent = chooseOpponent();
    if (opponent < 0 || opponents == NULL || opponents[opponent] == NULL) {
        fprintf(stderr, "Aucun adversaire disponible.\n");
        return -1;
    }
    int previousSessionCount = session_count;
    initSession(name, opponents[opponent]->name);
    if (session_count == previousSessionCount) {
        return -1; // la session n'a pas pu être créée
    }

    printf("Appuyez sur Entrée pour connaître le résultat.");
    fflush(stdout);
    int character;
    do {
        character = getchar();
    } while (character != '\n' && character != EOF); // éviter une boucle infinie sur EOF

    obtainScore();
    viewScore();
    return opponent * 2 + sessions[session_count - 1].winner;
}

// Enregistre une partie dans l'historique du serveur principal, sans affichage :
// pour les parties qui se déroulent dans un autre processus
void recordSession(const char* game, const char* player2, int winner) {
    if (game == NULL || myself == NULL) {
        return;
    }
    if (session_count >= MAX_SESSION_LENGTH) {
        freeAllSessions();
    }
    if (sessions == NULL) {
        sessions = calloc(MAX_SESSION_LENGTH, sizeof(Session));
        if (sessions == NULL) {
            fprintf(stderr, "Erreur d'allocation de mémoire pour les sessions.\n");
            return;
        }
    }
    snprintf(sessions[session_count].game, sizeof(sessions[session_count].game), "%s", game);
    snprintf(sessions[session_count].me, sizeof(sessions[session_count].me), "%s", myself->name);
    snprintf(sessions[session_count].player2, sizeof(sessions[session_count].player2), "%s",
             player2 == NULL ? "L'ordinateur" : player2);
    sessions[session_count].winner = winner;
    session_count++;
}
