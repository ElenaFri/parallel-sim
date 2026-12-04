#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "init.h"
#include "launcher.h"
#include "server.h"

/* games_sim v1.2
 * Simulation monolithique d'un serveur de jeux.
 * Avec menu.
 * Exécution des opérations en parallèle, avec threading.
 */
int main(void) {
    // Initialiser le générateur de nombres aléatoires
    srand((unsigned int)time(NULL));

    // Initialiser la BDD
    initGlobalMemory();

    // (Re)lancer le menu, jusqu'à ce que le joueur sorte
    showPrompt();

    // Jouer
    menu();

    // Nettoyer les sessions restantes
    freeAllSessions();

    return EXIT_SUCCESS;
}
