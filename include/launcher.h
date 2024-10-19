#pragma once

#include <stdbool.h> // pour manipuler les booléens plus aisément
#include "server.h"

/* Structures */
typedef struct {
	char name[25];
	Game* games;
	bool* scores; // true si gagné, false si perdu
} Player;

extern Player* myself; // doit obligatoirement être placé après la définition de la struct

/* Fonctions */
// Initialiser un joueur & libérer la mémoire allouée pour lui
void initPlayer(char* name);
void freePlayer(Player* player);

// Rentrer sur le serveur & ressortir
void enterServer();
void quit();

// Jouer
void playSolo(char* name);
void playCombat(char* name);
