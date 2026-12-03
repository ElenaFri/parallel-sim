#include "launcher.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int sent_messages;

int sendToMainServer(client *clt, const char *message, int numServer) {
    assert(clt != NULL);
    assert(message != NULL);
    assert(numServer >= 0 && numServer < NUM_SERVERS);
    sent_messages++;
    return 0;
}

static void test_sessions_are_isolated_by_client(void) {
    client alice = {0};
    client bob = {0};
    snprintf(alice.pseudo, sizeof(alice.pseudo), "Alice");
    snprintf(bob.pseudo, sizeof(bob.pseudo), "Bob");

    assert(initSession(&alice, 4, "Echecs", NULL) == 0);
    assert(initSession(&bob, 5, "Go", "Capitaine Haddock") == 0);
    assert(alice.session_count == 1);
    assert(bob.session_count == 1);
    assert(strcmp(alice.sessions[0].me, "Alice") == 0);
    assert(strcmp(alice.sessions[0].player2, "L'ordinateur") == 0);
    assert(strcmp(bob.sessions[0].me, "Bob") == 0);
    assert(strcmp(bob.sessions[0].player2, "Capitaine Haddock") == 0);

    obtainScore(&alice);
    assert(alice.sessions[0].winner == 0 || alice.sessions[0].winner == 1);
    assert(bob.sessions[0].winner == -1);
    viewScore(&alice, 4);
    viewHistory(&bob, 5);
    assert(sent_messages > 0);
}

static void test_session_limit_and_cleanup(void) {
    client alice = {0};
    client bob = {0};
    snprintf(alice.pseudo, sizeof(alice.pseudo), "Alice");
    snprintf(bob.pseudo, sizeof(bob.pseudo), "Bob");

    for (int i = 0; i < MAX_SESSION_LENGTH; i++) {
        char game[25];
        snprintf(game, sizeof(game), "Game%d", i);
        assert(initSession(&alice, 4, game, NULL) == 0);
    }
    assert(initSession(&alice, 4, "Overflow", NULL) == -1);
    assert(alice.session_count == MAX_SESSION_LENGTH);
    assert(strcmp(alice.sessions[0].game, "Game0") == 0);

    assert(initSession(&bob, 4, "独立", NULL) == 0);
    freeAllSessions(&alice);
    assert(alice.session_count == 0);
    assert(bob.session_count == 1);
    assert(strcmp(bob.sessions[0].game, "独立") == 0);
    viewScore(&alice, 4);
    viewHistory(&alice, 4);
}

int main(void) {
    test_sessions_are_isolated_by_client();
    test_session_limit_and_cleanup();
    puts("launcher tests: ok");
    return 0;
}
