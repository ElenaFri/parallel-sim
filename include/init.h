#pragma once

#include "game.h"

#define DEBUG printf("Line %d: WTF?\n", __LINE__);

extern Memory* globMem;

// À faire avant le commencer
void initGlobalMemory();
void showPrompt();

// À faire à la fin
void clean();
