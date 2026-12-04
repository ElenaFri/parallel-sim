#include "launcher.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_opponents_cleanup(void) {
    initOpponents();
    assert(opponents != NULL);
    assert(opponents[0] != NULL);
    assert(opponents[0]->name[0] != '\0');
    opponentsQuit();
    assert(opponents == NULL);

    initOpponents();
    assert(opponents != NULL);
    opponentsQuit();
}

static void test_session_limit_and_cleanup(void) {
    freeAllSessions();
    for (int i = 0; i < 10; i++) {
        initSession("Tetris", NULL);
        assert(session_count == i + 1);
        obtainScore();
    }

    initSession("Snake", NULL);
    assert(session_count == 1);
    obtainScore();
    viewScore();
    freeAllSessions();
    assert(session_count == 0);
    viewScore();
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

int main(void) {
    test_opponents_cleanup();
    test_session_limit_and_cleanup();
    test_record_session();
    puts("launcher tests: ok");
    return 0;
}
