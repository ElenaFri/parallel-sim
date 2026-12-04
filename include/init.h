#pragma once

#include "game.h"

extern Memory* globMem;
extern int shmid;

void initGlobalMemory(void);
int attachGlobalMemoryFromEnv(void);
void detachGlobalMemory(void);
void showPrompt(void);
void clean(void);
