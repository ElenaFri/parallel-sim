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
void enterServer(client* clt, int numServeur);
void quit();

// Gérer les adversaires
void initOpponents();
void listOpponents(client* clt, int numServeur);
int chooseOpponent(client* clt, int numServeur);
void opponentsQuit();

// Gérer les parties
void initSession(client* clt, int numServeur, char* game, char* player2);
void freeAllSessions();
void obtainScore();

// Affichage des résultats
void viewScore(client* clt, int numServeur);
void viewHistory(client* clt, int numServeur);

// Jouer
void playSolo(char* name);
void playCombat(char* name);
