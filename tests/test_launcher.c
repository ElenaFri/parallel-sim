#include "launcher.h"

#include <assert.h>
#include <stdio.h>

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

int main(void) {
    test_opponents_cleanup();
    test_session_limit_and_cleanup();
    puts("launcher tests: ok");
    return 0;
}
