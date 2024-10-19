#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GAMES_NB 20

extern int gamesOnServer;

/* Structures */
typedef struct {
	char name[25];
	char* code; // NULL si le jeu n'a pas encore été téléchargé
	float size;
} Game;

typedef enum {
	OP_UNAVAILABLE, // Si le jeu n'a pas encore été téléchargé
	OP_READY,	// Téléchargé mais en standby
	OP_PENDING, // En file d'attente
	OP_RUNNING, // En cours d'exécution
	OP_COMPLETE, // Terminé sans erreur(s)
	OP_FAILED // Terminé avec erreur(s)
} Status;

typedef struct {
	Game games[GAMES_NB];
	Status gameStatuses[GAMES_NB];
	int operationCount; // Nombre d'opérations en cours
} Memory;

/* Fonctions */
// Initialisation & libération de la mémoire
void initGame(char* name, Game* game);
void freeGame(Game* game);
// Remplissage & libération de la base de données
void addGame(char* name, Memory* mem);
void populate(Memory* mem);
void freeMemory(Memory* mem);

