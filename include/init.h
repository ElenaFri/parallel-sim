#pragma once

#include "game.h"

#define DEBUG printf("debug: %s %d\n", __func__, __LINE__);

extern Memory* globMem;

// À faire avant le commencer
void initGlobalMemory();
void showPrompt();

// À faire à la fin
void clean();
