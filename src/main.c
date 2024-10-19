#include "init.h"

/* games_sim v0
 * Simulation basique d'un serveur de jeux.
 * Avec menu.
 */
int main(int argc, char *argv[]) {
		// Initialiser la BDD
		initGlobalMemory();

		// Rentrer sur le serveur
		enterServer();

		// (Re)lancer le menu, jusqu'à ce que le joueur sorte
		showPrompt();
		menu();

    return -1; // Flag d'erreur. Normalement, le joueur ne retrouve jamais ici - il sort depuis le menu
}
