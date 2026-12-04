#pragma once

#include <signal.h>
#include <time.h>
#include <sys/types.h>

#include "game.h"

extern volatile sig_atomic_t shutdownRequested;

/* 1: interactive/blocking operation, 0: detached operation. */
typedef struct {
    int code;
    char name[25];
    char url[200];
    int flag;
} OpRequest;

void menu(void);
void initRequest(int code, OpRequest* request);
int executeRequest(OpRequest op);
void end(void);
int getGameIndex(const char* name);
void viewMenu(void);
void printDownloadProgress(void);
int downloadingGame(int index, const char* newGame);
void logExecutionTime(int operationCode, const char* gameName, double timeTaken);
void installChildReaper(void);
