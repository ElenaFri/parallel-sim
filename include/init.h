// init.h
#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

/* Fonctions */
// Initialisation & libération de la mémoire
void initGame(char* name, Game* game);
void freeGame(Game* game);
// Remplissage & libération de la base de données
void addGame(char* name, Memory* mem);
void populate(Memory* mem);
void freeMemory(Memory* mem);
// Convertit les statuts (numériques) en chaîne de caractères
const char* statusToString(Status status);

/* Fonctions supplémentaires */
void initGlobalMemory();
void showPrompt();
void clean();
