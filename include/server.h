#pragma once

#include <unistd.h> // pour usleep()
#include <signal.h>
#include <time.h> // pour le chrono
#include <sys/types.h>
#include <sys/wait.h>

#include "game.h"

#define NUM_SERVERS 6

extern volatile sig_atomic_t shutdownRequested;
extern int pipeFds[NUM_SERVERS][2];
extern pid_t serverPids[NUM_SERVERS];
extern int sessionResultFds[2]; // pipe de retour : résultats des parties

#define SESSION_RESULT_FD 3

/* Résultat d'une partie, transmis au serveur principal par le pipe de retour */
typedef struct {
	char game[25];
	char player2[25];
	int winner; // 0 : le joueur, 1 : son adversaire
} SessionResult;

/* Structures */
typedef struct {
	int code; // Code de l'opération : 1-recherche, 2-liste, 3-ajout,
					// 4-suppression, 5-simulation solo, 6-simulation combat
	char name[25];
	char url[200]; // Adresse de téléchargement
	int flag; // 1 si opération bloquante, 0 si opération non bloquante
} OpRequest;

/* Fonctions */
// Menu des opérations
void menu();
void initRequest(int code, OpRequest* request);
int executeRequest (OpRequest op);
void end();
void stopServers(void);

// Opérations
// Retournent -1 sur un échec, 0 ou une valeur spécifique (positive) en cas de succès
int searchGame(char* name);
int listGames();
int loadGame(char* url);
float delGame(char* name);

// Utilitaires
void launchServers();
int getGameIndex(const char* name);
void viewMenu();
void printDownloadProgress();
int downloadingGame(int index, char* newGame);
void logExecutionTime(int operationCode, const char *gameName, double timeTaken);
