#pragma once

#include <stdbool.h> // pour manipuler les booléens plus aisément
#include "init.h"
#include "server.h"

/* Structures */
typedef struct {
	char name[25];
	Game* games;
	bool* scores; // true si gagné, false si perdu
} Player;

typedef struct {
	char game[25];
	char me[25];
	char player2[25];
	int winner; // numéro du gagnant, soit 0 (si c'est le joueur) ou 1 (si c'est son adversaire)
} Session;

extern Player* myself; // doit obligatoirement être placé après la définition de la struct
extern Player** opponents; // tableau d'adversaires possibles
extern Session* sessions; // tableau de parties
extern int session_count; // nombre de parties

/* Fonctions */
// Initialiser un joueur & libérer la mémoire allouée pour lui
void initPlayer(Player*player, char* name);
void freePlayer(Player* player);

// Rentrer sur le serveur & ressortir
void enterServer();
void quit();

// Gérer les adversaires
void initOpponents();
void listOpponents();
int chooseOpponent();
void opponentsQuit();

// Gérer les parties
void initSession(char* game, char* player2);
void freeAllSessions();
void obtainScore();

// Affichage des résultats
void viewScore();
void viewHistory();

// Enregistre une partie sans affichage, pour celles jouées dans un serveur dédié
void recordSession(const char* game, const char* player2, int winner);

// Jouer
void playSolo(char* name);
void playCombat(char* name);
