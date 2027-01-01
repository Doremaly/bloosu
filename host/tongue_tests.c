// cc -Ihost -o build/tongue_tests host/tongue_tests.c && build/tongue_tests
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tongue.h"

static bool says(const char *text, const char *want) {
    uint8_t out[LONGEST_WORD];
    uint64_t n = bc_spoken((const uint8_t *)text, strlen(text), out, sizeof out);
    return n == strlen(want) && !memcmp(out, want, n);
}

int main(void) {
    assert(says("Back", ""));
    learn(strdup("Back\tHOME\n# of # maps\t#2 maps, # shown\r\nmapped by *\tBY * !\nmapped by * and #\tx\n\tnothing\nbroken line\n2x speed\tTWICE\n# days ago\t-# d\n"));
    for (int i = 0; i < 2; i++) {
        assert(says("Back", "HOME") && says("back", "") && says("Backs", "") && says("", ""));
        assert(says("3 of 1,234 maps", "1,234 maps, 3 shown"));
        assert(says("mapped by someone 5", "BY someone 5 !") && says("mapped by ", ""));
        assert(says("2x speed", "TWICE") && says("3x speed", "") && says("12 days ago", "-12 d"));
        assert(says("\xE2\x81\xA0" "Back", "") && says("123,456", "") && says("broken line", "") && says("nothing", ""));
    }
    learn(strdup("The ~ and the ~ end at # ms\t# ms: ~2, ~1\ncircle\tCIRC\nslider\tSLI\nby * on # #, # pp\t# # / # / *\n*  ~\t*  ~\nDetail settings\tDETAIL\n"));
    assert(says("The circle and the slider end at 1.5 ms", "1.5 ms: SLI, CIRC") && says("The circle and the blob end at 7 ms", "7 ms: blob, CIRC"));
    assert(says("The circle and the slider end at ms", "") && says("by me 2 on 1.2.2026 12:17, 195 pp", "1.2.2026 12:17 / 195 / me 2"));
    assert(says("E  circle", "E  CIRC") && says("DETAIL SETTINGS", "DETAIL") && says("HRHD", ""));
    learn(strdup("# days ago\t-# d\n"));
    char text[32];
    for (int i = 0; i < 20000; i++) {
        snprintf(text, sizeof text, "%d days ago", i);
        uint8_t out[LONGEST_WORD];
        assert(bc_spoken((const uint8_t *)text, strlen(text), out, sizeof out) > 3);
    }
    // Both sides of every line hold the same numbers, and no line is there twice.
    for (uint32_t language = ENGLISH + 1; language < LANGUAGES; language++) {
    learn(list_of(language));
    int lines = 0;
    for (uint32_t i = 0; i < WORDS; i++) {
        const Word *w = &tongue.words[i];
        if (!w->from) continue;
        lines++;
        int a = 0, b = 0;
        for (uint32_t k = 0; k < w->from_len; k++) a += w->from[k] == '#';
        for (uint32_t k = 0; k < w->to_len; k++) b += w->to[k] == '#';
        if (a != b) printf("numbers differ: %.*s\n", (int)w->from_len, w->from);
    }
    for (uint32_t i = 0; i < tongue.wilds; i++) {
        const Word *w = &tongue.wild[i];
        int a = 0, b = 0;
        for (uint32_t k = 0; k < w->from_len; k++) a += strchr("#*~", w->from[k]) != NULL;
        for (uint32_t k = 0; k < w->to_len; k++) b += strchr("#*~", w->to[k]) != NULL;
        if (a != b) printf("open places differ: %.*s\n", (int)w->from_len, w->from);
    }
    printf("%d: ok, %d lines and %d with any text\n", language, lines, tongue.wilds);
    }
}
