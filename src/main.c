#include <time.h>
#include "init.h"
#include "server.h"

/* games_sim v3.0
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

    // Fermer le socket avant d'arrêter
    if (server_socket != -1) {  // Vérifie que le socket est valide
        close(server_socket);
        printf("\t[Socket fermé]\n");
    }

    // Appel aux fonctions de nettoyage
    end();
    stopZombies();
    
    exit(0);
}

int main(int argc, char *argv[]) 
{
    // Vérifie si le port du server à été spécifié
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    int port = atoi(argv[1]);


    // Préparer le terrain
    stopZombies();
    signal(SIGINT, termination_handler);

    // Initialiser le générateur de nombres aléatoires
    srand(time(NULL));

    // Initialiser la BDD
    initGlobalMemory();

    // Lancer les serveurs de sous-traitance
    launchServers();

    // Lancer le serveur socket
    create_socket(port);

    // (Re)lancer le menu, jusqu'à ce que le joueur sorte
    showPrompt();

    // Jouer
    menu();

    // Nettoyer
    freeAllSessions();

    return 0;
}
