#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAMES_NB 20

/* Structures */
typedef struct {
	char name[25];
	char* code; // NULL si le jeu n'a pas encore été téléchargé
	float size;
} Game;

typedef struct {
	Game games[GAMES_NB];
	int memAddr[GAMES_NB];
} Memory;

typedef struct {
	char* code; // Correspond au code de la structure Game
	char* role; // joueur
} GameMemory;

/* Fonctions */
// Initialisation
void initGame(char* name, char* code, float size, Game* game);
// Téléchargement
void loadGame(char* name, Memory* mem);
// Lancement
void launchGame(char* name, GameMemory* gameMem);

