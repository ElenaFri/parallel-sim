// launcher.c
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "init.h"
#include "launcher.h"
#include "communication.h"

/* Fonction pour créer tous les FIFOs */
void create_fifos() {
    // Créer les pipes nommés avec les permissions appropriées
    mkfifo(COMBAT_SERV_INPUT, 0666);
    mkfifo(COMBAT_SERV_OUTPUT, 0666);

    mkfifo(JEUSERV_INPUT, 0666);
    mkfifo(JEUSERV_OUTPUT, 0666);

    mkfifo(SEARCH_SERV_INPUT, 0666);
    mkfifo(SEARCH_SERV_OUTPUT, 0666);

    mkfifo(LIST_SERV_INPUT, 0666);
    mkfifo(LIST_SERV_OUTPUT, 0666);

    mkfifo(LOAD_SERV_INPUT, 0666);
    mkfifo(LOAD_SERV_OUTPUT, 0666);

    mkfifo(DEL_SERV_INPUT, 0666);
    mkfifo(DEL_SERV_OUTPUT, 0666);

    mkfifo(PLAY_SOLO_SERV_INPUT, 0666);
    mkfifo(PLAY_SOLO_SERV_OUTPUT, 0666);

    mkfifo(PLAY_COMBAT_SERV_INPUT, 0666);
    mkfifo(PLAY_COMBAT_SERV_OUTPUT, 0666);

    // Ajouter d'autres pipes si nécessaire
}

/* Fonction pour lancer les serveurs dédiés */
void launch_dedicated_servers() {
    pid_t pid;

    // Lancer CombatServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for CombatServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./combat_serv", "combat_serv", NULL);
        perror("execl CombatServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer JeuServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for JeuServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./jeuserv", "jeuserv", NULL);
        perror("execl JeuServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer SearchServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for SearchServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./search_serv", "search_serv", NULL);
        perror("execl SearchServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer ListServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for ListServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./list_serv", "list_serv", NULL);
        perror("execl ListServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer LoadServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for LoadServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./load_serv", "load_serv", NULL);
        perror("execl LoadServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer DelServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for DelServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./del_serv", "del_serv", NULL);
        perror("execl DelServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer PlaySoloServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for PlaySoloServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./play_solo_serv", "play_solo_serv", NULL);
        perror("execl PlaySoloServ failed");
        exit(EXIT_FAILURE);
    }

    // Lancer PlayCombatServ
    pid = fork();
    if (pid < 0) {
        perror("Fork failed for PlayCombatServ");
        exit(EXIT_FAILURE);
    } else if (pid == 0) { // Processus enfant
        execl("./play_combat_serv", "play_combat_serv", NULL);
        perror("execl PlayCombatServ failed");
        exit(EXIT_FAILURE);
    }

    // Ajouter d'autres serveurs dédiés si nécessaire
}
