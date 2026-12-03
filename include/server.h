#pragma once

#include <unistd.h> // pour usleep()
#include <signal.h>
#include <time.h> // pour le chrono
#include <sys/types.h>
#include <sys/wait.h>
#include "game.h"

#define BUFFER_SIZE 1024 // Taille des réponses socket




extern int server_socket;
extern volatile sig_atomic_t shutdown_requested;
extern int gamesDownloaded;
extern pid_t serverPids[NUM_SERVERS];


/* Structures */
typedef struct {
	int index_client; // index du client qui execute la requete
	int code; // Code de l'opération : 1-recherche, 2-liste, 3-ajout,
					// 4-suppression, 5-simulation solo, 6-simulation combat
	char name[25];
	char url[200]; // Adresse de téléchargement
	int flag; // 1 si opération bloquante, 0 si opération non bloquante
} OpRequest;



/* Fonctions */
// Menu des opérations
void menu();
void initRequest(int code, OpRequest* request, int index_client);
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
void initializePipesForClient(int client_index); 
int sendToMainServer(client *clt, const char *message, int numServer); 
int getGameIndex(char* name);
void viewMenu();
const char* getViewMenu(); 
void printDownloadProgress(client *clt, int numServeur); 
int downloadingGame(int index, char* newGame, int client_index, int numServer);
void logExecutionTime(int operationCode, const char *gameName, double timeTaken);
