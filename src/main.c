#include <time.h>
#include <signal.h>
#include "init.h"
#include "launcher.h"
#include "server.h"

/* games_sim v2.2
 * Simulation multi-serveur d'un serveur de jeux.
 * Avec menu.
 * Exécution des opérations en parallèle par des serveurs dédiés.
 * Utilise les pipes.
 */

// Le nettoyage sera effectué dans le flot principal, hors du gestionnaire de signal.
static void termination_handler(int signum) {
    (void)signum;
    shutdownRequested = 1;
}

int main(void) {
		// Préparer le terrain
		struct sigaction action = {0};
		action.sa_handler = termination_handler;
		sigemptyset(&action.sa_mask);
		if (sigaction(SIGINT, &action, NULL) == -1) {
			perror("Impossible d'installer le gestionnaire SIGINT");
			return EXIT_FAILURE;
		}
		signal(SIGPIPE, SIG_IGN);

		// Initialiser le générateur de nombres aléatoires
		srand(time(NULL));

		// Initialiser la BDD
		initGlobalMemory();

		// Lancer les serveurs
		launchServers();

		// (Re)lancer le menu, jusqu'à ce que le joueur sorte
		showPrompt();

		// Jouer
		menu();

		// Nettoyer les sessions restantes après l'arrêt des serveurs.
		freeAllSessions();

		return 0;
}
