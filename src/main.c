#include <time.h>
#include "init.h"

/* games_sim v0
 * Simulation basique d'un serveur de jeux.
 * Avec menu.
 */
int main(int argc, char *argv[]) {
		// Initialiser le générateur de nombres aléatoires
		srand(time(NULL));

		// Initialiser la BDD
		initGlobalMemory();

		// (Re)lancer le menu, jusqu'à ce que le joueur sorte
		showPrompt();

		// Jouer
		menu();

		// Nettoyer
		freeAllSessions();

		return 0;
}
