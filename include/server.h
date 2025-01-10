#pragma once

#include <unistd.h> // pour usleep()
#include <time.h> // pour le chrono
#include "game.h"

extern int gamesDownloaded;

/* Structures */
typedef struct {
	int code; // Code de l'opération : 1-recherche, 2-liste, 3-ajout,
					// 4-suppression, 5-simulation solo, 6-simulation combat
	char name[25];
	char url[200]; // Adresse de téléchargement
	int flag; // 0 par défaut ; contiendra des informations sur la demande elle-même
} OpRequest;

/* Fonctions */
// Menu des opérations
void menu();
void initRequest(int code, OpRequest* request);
int executeRequest (OpRequest op);
void end();

// Opérations
// Retournent -1 sur un échec, 0 ou une valeur spécifique (positive) en cas de succès
int searchGame(char* name);
int listGames();
int loadGame(char* url);
float delGame(char* name);

// Utilitaires
int getGameIndex(char* name);
void viewMenu();
void printDownloadProgress();
int downloadingGame(int index, char* newGame);
void logExecutionTime(int operationCode, const char *gameName, double timeTaken);
