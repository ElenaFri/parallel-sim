#include <time.h>
#include "init.h"
#include "server.h"

/* games_sim v2.2
 * Simulation multi-serveur d'un serveur de jeux.
 * Avec menu.
 * Exécution des opérations en parallèle par des serveurs dédiés.
 * Utilise les pipes.
 */

// Tue les traces de serveurs connus
void stopZombies() {
    const char *command = "pkill -f \"search_server|list_server|load_server|del_server|play_solo_server|play_combat_server\"";
    int result = system(command);

    if (result == -1) {
        perror("pkill error");
        return;
    }

}

// Assure un nettoyage correct si CTRL + C
void termination_handler(int signum) {
	// Message personnalisé en fonction du signal envoyé
    switch (signum) {
        case SIGINT:
            printf("\n\t[Arrêt par SIGINT (CTRL+C)]\n");
            break;
        case SIGTERM:
            printf("\n\t[Arrêt par SIGTERM]\n");
            break;
        default:
            printf("\n\t[Arrêt par signal %d]\n", signum);
            break;
    }
    end();
    stopZombies();
    exit(0);
}

int main() {
		// Préparer le terrain
		stopZombies();
		signal(SIGINT, termination_handler);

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

		// Nettoyer
		freeAllSessions();

		return 0;
}
