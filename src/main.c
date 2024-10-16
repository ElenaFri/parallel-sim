#include "game.h"

/* games_sim v0
 * Simulation basique d'un serveur de jeux
 */

int main(int argc, char *argv[]) {
		// Initialiser une base de données
		Memory* mem = calloc(1, sizeof(Memory));
		populate(mem);

		// (Re)lancer le menu, jusqu'à ce que le joueur sorte
		menu();

		// Libérer la mémoire allouée
		freeMemory(mem);
    return 0;
}
