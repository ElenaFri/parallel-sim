#pragma once

#include <stddef.h>

#define GAMES_NB 20
#define GAME_CODE_MAX_SIZE 1001

extern int gamesOnServer;

typedef struct {
    char name[25];
    char code[GAME_CODE_MAX_SIZE];
    float size;
} Game;

typedef enum {
    OP_UNAVAILABLE,
    OP_READY,
    OP_PENDING,
    OP_RUNNING,
    OP_COMPLETE,
    OP_FAILED
} Status;

typedef struct {
    Game games[GAMES_NB];
    Status gameStatuses[GAMES_NB];
    int operationCount;
} Memory;

void initGame(const char* name, Game* game);
void freeGame(Game* game);
int addGame(const char* name, Memory* mem);
void populate(Memory* mem);
void freeMemory(Memory* mem);
const char* statusToString(Status status);
int setGameDownloaded(Game* game, Status* status);
int clearGameDownload(Game* game, Status* status);
int gameNameFromUrl(const char* url, char* name, size_t name_capacity);
