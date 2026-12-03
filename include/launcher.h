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

extern Player* myself; // doit obligatoirement être placé après la définition de la struct
extern Player** opponents; // tableau d'adversaires possibles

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
int chooseOpponent(client* clt, int numServeur, char* name, size_t name_capacity);
void opponentsQuit();

// Gérer les parties
int initSession(client* clt, int numServeur, char* game, char* player2);
void freeAllSessions(client* clt);
void obtainScore(client* clt);

// Affichage des résultats
void viewScore(client* clt, int numServeur);
void viewHistory(client* clt, int numServeur);

// Jouer
void playSolo(char* name);
void playCombat(char* name);
