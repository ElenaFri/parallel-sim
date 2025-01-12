#pragma once

#include "game.h"
#include "server.h"

#define DEBUG printf("Line %d: WTF?\n", __LINE__);

extern Memory* globMem;
extern int shmid;

// À faire avant le commencer
void initGlobalMemory();
void showPrompt();

// À faire à la fin
void clean();
