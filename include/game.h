#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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
// Initialisation & libération de la mémoire
void initGame(char* name, Game* game);
void freeGame(Game* game);
// Enregistrement, remplissage & libération de la base de données
void addGame(char* name, Memory* mem);
void populate(Memory* mem);
void freeMemory(Memory* mem);
// Lancement
void launchGame(char* name, GameMemory* gameMem);

