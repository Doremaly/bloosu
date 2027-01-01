// cc -Ihost -o build/tablet_tests host/tablet_tests.c -lm && build/tablet_tests
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#include "tablet.c"

static bool huion(void *ctx, uint8_t index, char *out, size_t len) {
    (void)ctx;
    snprintf(out, len, "%s", index == 201 ? "HUION_T173_190619" : "");
    return index == 201;
}

static bool silent(void *ctx, uint8_t index, char *out, size_t len) {
    (void)ctx, (void)index, (void)out, (void)len;
    return false;
}

static uint32_t reads(uint8_t format, uint8_t skip, const uint8_t *r, size_t len, Nib *n) {
    Seat s = { .format = format, .skip = skip };
    return read_pen(&s, r, len, n);
}

static bool is(Nib n, uint32_t x, uint32_t y, uint32_t press) { return n.x == x && n.y == y && n.press == press; }

int main(void) {
    Nib n = { 0 };
    uint8_t plain[12] = { 7, 0xA1, 0x34, 0x12, 0x78, 0x56, 0xFF, 0x1F };
    assert(reads(PLAIN, 0, plain, 8, &n) == PEN_MOVES && is(n, 0x1234, 0x5678, 0x1FFF));
    plain[10] = 1;
    assert(reads(XP_PEN, 0, plain, 12, &n) == PEN_MOVES && is(n, 0x11234, 0x5678, 0x1FFF));
    assert(reads(XP_PEN, 0, plain, 10, &n) == PEN_MOVES && is(n, 0x1234, 0x5678, 0x1FFF));
    plain[7] = 0x3F;
    assert(reads(XP_PEN_SOFT, 0, plain, 10, &n) == PEN_MOVES && n.press == 0x1FFF);
    assert(reads(XP_PEN, 0, (uint8_t[12]){ 7, 0xC0 }, 12, &n) == PEN_GONE);
    assert(reads(XP_PEN, 0, (uint8_t[12]){ 7, 0xF2 }, 12, &n) == PEN_KEEPS);
    assert(reads(XP_PEN_2, 0, (uint8_t[14]){ 7, 0xA1, 1, 0, 2, 0, 3, 0, 0, 0, 1, 1, 0, 1 }, 14, &n) == PEN_MOVES && is(n, 0x10001, 0x10002, 0x2003));
    assert(reads(UCLOGIC_TILT, 0, (uint8_t[12]){ 8, 0xE0, 1, 1, 1 }, 12, &n) == PEN_KEEPS);
    assert(reads(GIANO, 0, (uint8_t[12]){ 8, 0x81, 1, 0, 2, 0, 3, 0, 1, 1 }, 12, &n) == PEN_MOVES && is(n, 0x10001, 0x10002, 3));
    assert(reads(INTUOS, 0, (uint8_t[10]){ 2, 0xF1, 1, 0, 2, 0, 3, 0 }, 10, &n) == PEN_MOVES && is(n, 1, 2, 3));
    assert(reads(INTUOS, 1, (uint8_t[11]){ 9, 2, 0x80 }, 11, &n) == PEN_GONE);
    assert(reads(INTUOS_1, 0, (uint8_t[10]){ 2, 0xE1, 1, 2, 3, 4, 5, 0x40, 0, 3 }, 10, &n) == PEN_MOVES && is(n, 0x0102 << 1 | 1, 0x0304 << 1 | 1, 5 << 3 | 2 | 1));
    assert(reads(INTUOS_2, 0, (uint8_t[16]){ 0x10, 0x61, 1, 0, 1, 2, 0, 1, 3, 0 }, 16, &n) == PEN_MOVES && is(n, 0x10001, 0x10002, 3));
    assert(reads(INTUOS_2, 0, (uint8_t[16]){ 0x11, 0x61 }, 16, &n) == PEN_KEEPS);
    assert(reads(VEIKK_1, 0, (uint8_t[9]){ 9, 0x41, 0xA1, 1, 0, 2, 0, 3, 0 }, 9, &n) == PEN_MOVES && is(n, 1, 2, 3));
    assert(reads(BAMBOO, 0, (uint8_t[9]){ 2, 0xA1, 1, 0, 2, 0, 3, 1 }, 9, &n) == PEN_MOVES && is(n, 1, 2, 0x103));
    assert(reads(BAMBOO, 0, (uint8_t[9]){ 2 }, 9, &n) == PEN_GONE && reads(BAMBOO, 0, (uint8_t[9]){ 2, 0xE1, 1 }, 9, &n) == PEN_KEEPS);
    assert(reads(VEIKK_A15, 0, (uint8_t[9]){ 9, 0x41, 0x20, 1, 0, 2, 0, 3, 0 }, 9, &n) == PEN_MOVES && is(n, 1, 2, 3));
    assert(reads(KAMVAS, 0, (uint8_t[12]){ 8, 0x81, 1, 0, 1, 2, 0, 3, 0 }, 12, &n) == PEN_MOVES && is(n, 0x10001, 2, 3));
    assert(reads(GENIUS_2, 0, (uint8_t[8]){ 2, 1, 0, 2, 0, 4, 3, 0 }, 8, &n) == PEN_MOVES && is(n, 1, 2, 3));
    assert(reads(WOODPAD, 0, (uint8_t[12]){ 1, 1, 0, 0, 0, 2, 0, 0, 0, 7, 3, 0 }, 12, &n) == PEN_MOVES && is(n, 1, 2, 3));
    assert(reads(PL, 0, (uint8_t[8]){ 2, 0x41, 1, 1, 0x01, 1, 2, 0x41 }, 8, &n) == PEN_MOVES && is(n, 0x4081, 0x4082, 4) && reads(PL, 0, (uint8_t[8]){ 2 }, 8, &n) == PEN_GONE);
    for (uint8_t f = PLAIN; f <= LAST_FORMAT; f++) for (uint8_t skip = 0; skip < 2; skip++) for (int b = 0; b < 256; b++) for (size_t len = 0; len < 20; len++) {
        uint8_t *tight = (uint8_t[20]){ 0 } + (20 - len);
        if (len > 1u + skip) tight[1 + skip] = (uint8_t)b;
        reads(f, skip, tight, len, &n);
    }

    const Seat *s = seat_of(0x256c, 0x006d, 12, 0, huion, NULL);
    assert(s && strstr(TABLETS[s->tablet].name, "Huion"));
    assert(!seat_of(0x256c, 0x006d, 12, 0, silent, NULL) || !*seat_of(0x256c, 0x006d, 12, 0, silent, NULL)->asks);
    assert(!seat_of(0x05ac, 0x0001, 8, 0, silent, NULL));
    assert(text_fits("\002ab\001\003", 5, "ab7") && !text_fits("\002ab\001\003", 5, "ab77") && !text_fits("\002ab\001\003", 5, "xab7"));
    assert(text_fits("b7", 2, "ab77") && text_fits("\004\002ab", 4, "xab") && !text_fits("\004\002ab", 4, "abc"));
    for (size_t i = 0; i < sizeof SEATS / sizeof *SEATS; i++) {
        assert(SEATS[i].tablet < sizeof TABLETS / sizeof *TABLETS);
        const Tablet *t = &TABLETS[SEATS[i].tablet];
        assert(t->wide > 0 && t->tall > 0 && t->most_x > 0 && t->most_y > 0 && t->most_press > 0);
        uint8_t bytes[LONGEST_REPORT];
        size_t len;
        char kind;
        for (const char *w = SEATS[i].wake; (w = wake_step(w, &kind, bytes, &len));) assert(len && len < LONGEST_REPORT && (kind == 's' || kind == 'f' || kind == 'o'));
        texts_fit(SEATS[i].asks, huion, NULL);
    }

    Tablet t = { "", 160, 100, 32000, 20000, 8191, 0 };
    float x, y;
    map_pen(&t, (Patch){ 80, 45, 80, 50, 0, 0 }, &(Nib){ 16000, 10000, 0 }, &x, &y);
    assert(x == 0.5f && y == 0.5f);
    map_pen(&t, (Patch){ 80, 45, 80, 50, 0, 0 }, &(Nib){ 12000, 10000, 0 }, &x, &y);
    assert(fabsf(x - 0.25f) < 1e-5f && y == 0.5f);
    map_pen(&t, (Patch){ 0 }, &(Nib){ 32000, 0, 0 }, &x, &y);
    assert(x == 1.0f && y == 0.0f);
    map_pen(&t, (Patch){ 80, 40, 0, 0, 90, 0 }, &(Nib){ 16000, 12000, 0 }, &x, &y);
    assert(fabsf(x - 0.625f) < 1e-5f && fabsf(y - 0.5f) < 1e-5f);
    map_pen(&t, (Patch){ 80, 40, 150, 5, 0, 0 }, &(Nib){ 32000, 0, 0 }, &x, &y);
    assert(fabsf(x - 1.0f) < 1e-5f && fabsf(y) < 1e-5f);

    assert(!pen_down(&t, 0, &(Nib){ .press = 300 }, false) && pen_down(&t, 0, &(Nib){ .press = 300 }, true) && pen_down(&t, 0, &(Nib){ .press = 400 }, false) && !pen_down(&t, 0, &(Nib){ 0 }, true));
    assert(!pen_down(&t, 0.5f, &(Nib){ .press = 4100 }, false) && pen_down(&t, 0.5f, &(Nib){ .press = 4100 }, true) && pen_down(&t, 1, &(Nib){ .press = 8191 }, false));

    static const uint8_t d[] = { 0x05, 0x0D, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x07, 0x75, 0x08, 0x95, 0x0B, 0x81, 0x02, 0x85, 0x02, 0x95, 0x09, 0x91, 0x02, 0xC0 };
    uint32_t in, out;
    bool numbered;
    report_sizes(d, sizeof d, &in, &out, &numbered);
    assert(in == 12 && out == 10 && numbered);
    static const uint8_t bare[] = { 0x75, 0x01, 0x95, 0x03, 0x81, 0x02, 0x75, 0x05, 0x95, 0x01, 0x81, 0x03 };
    report_sizes(bare, sizeof bare, &in, &out, &numbered);
    assert(in == 2 && out == 0 && !numbered);
    puts("tablets ok");
}
