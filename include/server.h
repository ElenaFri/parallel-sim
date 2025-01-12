#pragma once

#include <unistd.h> // pour usleep()
#include <signal.h>
#include <time.h> // pour le chrono
#include <sys/types.h>
#include <sys/wait.h>

#include "game.h"

#define NUM_SERVERS 6
#define NBCLIENT 20 // Nombre de connexions autorisées
#define BUFFER_SIZE 1024 // Taille des réponses socket

extern int server_socket;
extern int gamesDownloaded;
extern int pipeFds[NUM_SERVERS][2];
extern pid_t serverPids[NUM_SERVERS];

/* Structures */
typedef struct {
	int code; // Code de l'opération : 1-recherche, 2-liste, 3-ajout,
					// 4-suppression, 5-simulation solo, 6-simulation combat
	char name[25];
	char url[200]; // Adresse de téléchargement
	int flag; // 1 si opération bloquante, 0 si opération non bloquante
} OpRequest;

typedef struct 
{
	int sock; // Numero de la connection du client
	char pseudo[25]; // Pseudo du client
	Status gameStatuses[GAMES_NB]; // Statut de chaque jeu du client
} client;


extern client clients[NBCLIENT];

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

// Gestion des connections
int create_socket(int port);
void* handle_client(void* client_socket); 
void launchServers();

// Utilitaires
int getGameIndex(char* name);
void viewMenu();
const char* getViewMenu(); 
void printDownloadProgress();
int downloadingGame(int index, char* newGame);
void logExecutionTime(int operationCode, const char *gameName, double timeTaken);
