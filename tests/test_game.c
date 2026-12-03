#include "game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_add_game_validation_and_capacity(void) {
    Memory memory = {0};
    memory.operationCount = 42;
    gamesOnServer = 0;

    int index = addGame("Echecs", &memory);
    assert(index == 0);
    assert(strcmp(memory.games[index].name, "Echecs") == 0);
    assert(memory.games[index].size >= 1.0f);
    assert(memory.games[index].size < (float)GAME_CODE_MAX_SIZE);
    assert(memory.operationCount == 42);
    assert(gamesOnServer == 1);

    assert(addGame("Echecs", &memory) == index);
    assert(gamesOnServer == 1);
    assert(addGame(NULL, &memory) == -1);
    assert(addGame("", &memory) == -1);
    assert(addGame("invalid", NULL) == -1);

    char too_long[sizeof(memory.games[0].name) + 1];
    memset(too_long, 'x', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    assert(addGame(too_long, &memory) == -1);

    for (int i = 1; i < GAMES_NB; i++) {
        char name[sizeof(memory.games[0].name)];
        snprintf(name, sizeof(name), "Game%d", i);
        assert(addGame(name, &memory) == i);
    }
    assert(addGame("Overflow", &memory) == -1);
    assert(gamesOnServer == GAMES_NB);
}

static void test_download_and_remove_game(void) {
    client player = {0};
    Game game = {.name = "Tetris", .size = 3.9f};

    assert(markGameDownloaded(&player, 2, &game) == 0);
    assert(player.gameStatuses[2] == OP_READY);
    assert(strcmp(player.code[2], "***") == 0);

    assert(removeDownloadedGame(&player, 2) == 0);
    assert(player.gameStatuses[2] == OP_UNAVAILABLE);
    assert(player.code[2][0] == '\0');

    assert(markGameDownloaded(&player, -1, &game) == -1);
    assert(markGameDownloaded(&player, GAMES_NB, &game) == -1);
    assert(removeDownloadedGame(&player, GAMES_NB) == -1);

    game.size = 0.0f;
    assert(markGameDownloaded(&player, 0, &game) == -1);
    game.size = (float)GAME_CODE_MAX_SIZE;
    assert(markGameDownloaded(&player, 0, &game) == -1);
    game.size = NAN;
    assert(markGameDownloaded(&player, 0, &game) == -1);
}

static void test_game_name_from_url(void) {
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
    assert(gameNameFromUrl("https://a.com", name, 1) == -1);
}

static void test_status_to_string(void) {
    assert(strcmp(statusToString(OP_UNAVAILABLE), "Indisponible") == 0);
    assert(strcmp(statusToString(OP_READY), "Pret") == 0);
    assert(strcmp(statusToString((Status)99), "N/A") == 0);
}

int main(void) {
    test_add_game_validation_and_capacity();
    test_download_and_remove_game();
    test_game_name_from_url();
    test_status_to_string();
    puts("game tests: ok");
    return 0;
}
