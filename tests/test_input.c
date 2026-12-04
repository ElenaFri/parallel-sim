#include "input.h"

#include <assert.h>
#include <stdio.h>

static void test_menu_choice(void) {
    int choice = 0;
    assert(parseMenuChoice("1", &choice) == 0 && choice == 1);
    assert(parseMenuChoice(" 7\n", &choice) == 0 && choice == 7);
    assert(parseMenuChoice("0", &choice) == -1);
    assert(parseMenuChoice("8", &choice) == -1);
    assert(parseMenuChoice("1abc", &choice) == -1);
    assert(parseMenuChoice("", &choice) == -1);
    assert(parseMenuChoice(NULL, &choice) == -1);
    assert(parseMenuChoice("1", NULL) == -1);
}

static void test_download_url(void) {
    assert(isValidDownloadUrl("http://example.org/game.zip"));
    assert(isValidDownloadUrl("https://example.org"));
    assert(isValidDownloadUrl("ftp://example.org/game.zip"));
    assert(isValidDownloadUrl("www.example.org"));
    assert(!isValidDownloadUrl("https://"));
    assert(!isValidDownloadUrl("https:///path"));
    assert(!isValidDownloadUrl("file:///local"));
    assert(!isValidDownloadUrl(NULL));
}

int main(void) {
    test_menu_choice();
    test_download_url();
    puts("input tests: ok");
    return 0;
}
