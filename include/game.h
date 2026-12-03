#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_SERVERS 6
#define NBCLIENT 20 // Nombre de connexions autorisées
#define GAMES_NB 20
#define GAME_CODE_MAX_SIZE 1001
#define MAX_SESSION_LENGTH 10
extern int gamesOnServer;


typedef enum {
	OP_UNAVAILABLE, // 0 = Si le jeu n'a pas encore été téléchargé
	OP_READY,	// 1 = Téléchargé mais en standby
	OP_PENDING, // 2 = En file d'attente
	OP_RUNNING, // 3 = En cours d'exécution
	OP_COMPLETE, // 4 = Terminé sans erreur(s)
	OP_FAILED // 5 = Terminé avec erreur(s)
} Status;

typedef struct {
    char game[25];
    char me[25];
    char player2[25];
    int winner;
} Session;

typedef struct 
{
	int sock; // Numero de la connection du client
	char pseudo[25]; // Pseudo du client
	Status gameStatuses[GAMES_NB]; // Statut de chaque jeu du client
			char code[GAMES_NB][GAME_CODE_MAX_SIZE]; // Code embarqué dans la mémoire partagée
    Session sessions[MAX_SESSION_LENGTH];
    int session_count;
	int pipeFds[NUM_SERVERS][2]; // [0] pour lecture, [1] pour écriture, Deux pipe pour chaque serveur dédié
} client;


/* Structures */
typedef struct {
	char name[25];
	float size;
} Game;

typedef struct {
	client clients[NBCLIENT];
	Game games[GAMES_NB];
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
int markGameDownloaded(client* clt, int game_index, const Game* game);
int removeDownloadedGame(client* clt, int game_index);
int gameNameFromUrl(const char* url, char* name, size_t name_capacity);
