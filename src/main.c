#include "init.h"

/* games_sim v0
 * Simulation basique d'un serveur de jeux.
 * Avec menu.
 */
int main(int argc, char *argv[]) {
		// Initialiser la BDD
		initGlobalMemory();

		// (Re)lancer le menu, jusqu'à ce que le joueur sorte
		showPrompt();

		// Jouer
		menu();

		// On ne devrait jamais se retrouver là ! (V. menu())
		return -1;
}
