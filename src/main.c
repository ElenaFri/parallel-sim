#include <time.h>
#include "init.h"
#include "server.h"

/* games_sim v2.1
 * Simulation multi-serveur d'un serveur de jeux.
 * Avec menu.
 * Exécution des opérations en parallèle par des serveurs dédiés.
 * Utilise execv.
 */
int main() {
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
