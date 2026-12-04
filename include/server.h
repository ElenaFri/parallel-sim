#pragma once

#include <time.h> // pour le chrono
#include <unistd.h> // pour usleep()

#include "game.h"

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
int searchGame(const char* name);
int listGames();
int loadGame(const char* url);
float delGame(const char* name);

// Utilitaires
int getGameIndex(const char* name);
void viewMenu();
void printDownloadProgress();
int downloadingGame(int index, const char* newGame);
void logExecutionTime(int operationCode, const char *gameName, double timeTaken);
