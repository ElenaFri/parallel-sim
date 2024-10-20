#pragma once

#include <stdbool.h> // pour manipuler les booléens plus aisément
#include "server.h"

/* Structures */
typedef struct {
	char name[25];
	Game* games;
	bool* scores; // true si gagné, false si perdu
} Player;

typedef struct {
	int number;
	Game game;
	Player player1;
	Player player2;
	int winner; // numéro du gagnant
} GameSession;

extern Player* myself; // doit obligatoirement être placé après la définition de la struct
extern Player** opponents; // tableau d'adversaires possibles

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
void initGameSession();
void freeGameSession();

// Jouer
void playSolo(char* name);
void playCombat(char* name);
