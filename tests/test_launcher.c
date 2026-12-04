#include "launcher.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void setUp(void) {
    myself = malloc(sizeof(Player));
    assert(myself != NULL);
    initPlayer(myself, "Tintin");
}

static void tearDown(void) {
    quit();
    freeAllSessions();
}

static void test_opponents_cleanup(void) {
    initOpponents();
    assert(opponents != NULL);
    assert(opponents[0] != NULL);
    assert(opponents[0]->name[0] != '\0');
    opponentsQuit();
    assert(opponents == NULL);

    initOpponents(); // réinitialisation sans fuite de l'ancien tableau
    assert(opponents != NULL);
    opponentsQuit();
    assert(chooseOpponent() == -1); // aucun adversaire disponible
}

static void test_session_limit_and_cleanup(void) {
    freeAllSessions();
    assert(session_count == 0);

    for (int i = 0; i < 10; i++) {
        initSession("Tetris", NULL);
        assert(session_count == i + 1);
        obtainScore();
    }

    initSession("Snake", NULL); // limite atteinte : l'historique est réinitialisé
    assert(session_count == 1);
    obtainScore();
    viewScore();

    freeAllSessions();
    assert(session_count == 0);
    viewScore(); // affiche l'erreur sans planter
}

static void test_record_session(void) {
    freeAllSessions();
    assert(strcmp(opponentName(4), "Dupont et Dupond") == 0);
    assert(strcmp(opponentName(5), "L'ordinateur") == 0);

    recordSession("Tetris", "L'ordinateur", 0);
    assert(session_count == 1);
    recordSession("Go", opponentName(3), 1);
    assert(session_count == 2);
    viewHistory(); // affiche le tableau récapitulatif sans planter

    freeAllSessions();
    assert(session_count == 0);
}

static void test_history(void) {
    freeAllSessions();
    viewHistory(); // aucune partie : ne doit pas planter

    initSession("Go", NULL);
    obtainScore();
    viewHistory();
}

int main(void) {
    setUp();
    test_opponents_cleanup();
    test_session_limit_and_cleanup();
    test_history();
    test_record_session();
    tearDown();
    puts("launcher tests: ok");
    return 0;
}
