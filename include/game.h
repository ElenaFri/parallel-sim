#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAMES_NB 20
#define GAME_CODE_MAX_SIZE 1001

extern int gamesOnServer;

/* Structures */
typedef struct {
	char name[25];
	char code[GAME_CODE_MAX_SIZE]; // vide si le jeu n'a pas encore été téléchargé
	float size;
} Game;

typedef enum {
	OP_UNAVAILABLE, // 0 = Si le jeu n'a pas encore été téléchargé
	OP_READY,	// 1 = Téléchargé mais en standby
	OP_PENDING, // 2 = En file d'attente
	OP_RUNNING, // 3 = En cours d'exécution
	OP_COMPLETE, // 4 = Terminé sans erreur(s)
	OP_FAILED // 5 = Terminé avec erreur(s)
} Status;

typedef struct {
	Game games[GAMES_NB];
	Status gameStatuses[GAMES_NB];
	int operationCount; // Nombre d'opérations en cours
} Memory;

/* Fonctions */
// Initialisation & libération de la mémoire
void initGame(const char* name, Game* game);
void freeGame(Game* game);
// Remplissage & libération de la base de données
int addGame(const char* name, Memory* mem);
void populate(Memory* mem);
void freeMemory(Memory* mem);
// Convertit les statuts (numériques) en chaîne de caractères
const char* statusToString(Status status);
int setGameDownloaded(Game* game, Status* status);
int clearGameDownload(Game* game, Status* status);
int gameNameFromUrl(const char* url, char* name, size_t name_capacity);
