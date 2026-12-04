#include "game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_catalogue(void) {
    Memory memory = {0};
    gamesOnServer = 0;

    int index = addGame("Echecs", &memory);
    assert(index == 0);
    assert(strcmp(memory.games[index].name, "Echecs") == 0);
    assert(memory.games[index].size >= 1.0f);
    assert(memory.games[index].size < (float)GAME_CODE_MAX_SIZE);
    assert(memory.gameStatuses[index] == OP_UNAVAILABLE);
    assert(addGame("Echecs", &memory) == index);
    assert(gamesOnServer == 1);
    assert(addGame(NULL, &memory) == -1);
    assert(addGame("", &memory) == -1);
    assert(addGame("invalid", NULL) == -1);

    char tooLong[26];
    memset(tooLong, 'x', sizeof(tooLong) - 1);
    tooLong[sizeof(tooLong) - 1] = '\0';
    assert(addGame(tooLong, &memory) == -1);
    for (int i = 1; i < GAMES_NB; i++) {
        char name[25];
        snprintf(name, sizeof(name), "Game%d", i);
        assert(addGame(name, &memory) == i);
    }
    assert(addGame("Overflow", &memory) == -1);
}

static void test_download_state(void) {
    Game game = {.name = "Tetris", .size = 3.9f};
    Status status = OP_UNAVAILABLE;
    assert(setGameDownloaded(&game, &status) == 0);
    assert(status == OP_READY);
    assert(strcmp(game.code, "***") == 0);
    assert(clearGameDownload(&game, &status) == 0);
    assert(status == OP_UNAVAILABLE);
    assert(game.code[0] == '\0');
    assert(clearGameDownload(NULL, &status) == -1);

    game.size = 0.0f;
    assert(setGameDownloaded(&game, &status) == -1);
    game.size = (float)GAME_CODE_MAX_SIZE;
    assert(setGameDownloaded(&game, &status) == -1);
    game.size = NAN;
    assert(setGameDownloaded(&game, &status) == -1);
}

static void test_url_name(void) {
    char name[25];
    assert(gameNameFromUrl("https://example.com/games", name, sizeof(name)) == 0);
    assert(strcmp(name, "Example") == 0);
    assert(gameNameFromUrl("http://www.tetris.org", name, sizeof(name)) == 0);
    assert(strcmp(name, "Tetris") == 0);
    assert(gameNameFromUrl("ftp://snake.example:21/file", name, sizeof(name)) == 0);
    assert(strcmp(name, "Snake") == 0);
    assert(gameNameFromUrl("https:///missing-host", name, sizeof(name)) == -1);
    assert(gameNameFromUrl("https://www./", name, sizeof(name)) == -1);
    assert(gameNameFromUrl("file:///local", name, sizeof(name)) == -1);
}

int main(void) {
    test_catalogue();
    test_download_state();
    test_url_name();
    puts("game tests: ok");
    return 0;
}
