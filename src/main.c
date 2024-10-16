#include "game.h"

// games_sim v0
// Simulation basique d'un serveur de jeux

int main(int argc, char *argv[]) {
		Memory* mem = calloc(1, sizeof(Memory));
		populate(mem);
		menu();
		freeMemory(mem);
    return 0;
}
