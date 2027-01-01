// Graphics tablets without a driver: which tablet it is, how it is woken and what its reports say. The system parts are in
// host_mac.m and host_pc.c, the list of tablets is in tablets.h.
enum { PLAIN, UCLOGIC, UCLOGIC_TILT, UCLOGIC_1, UCLOGIC_2, GIANO, INSPIROY, XP_PEN, XP_PEN_AUX, XP_PEN_SOFT, XP_PEN_DECO, XP_PEN_2, INTUOS, INTUOS_1, INTUOS_2, INTUOS_3, BAMBOO, VEIKK, VEIKK_TILT, VEIKK_1, XENX, VEIKK_A15, UCLOGIC_0, KAMVAS, XENCELABS, ACEPEN, GENIUS, GENIUS_2, LIFETEC, WOODPAD, BOSTO, ROBOT, FMA, BAMBOO_PAD, PL, LAST_FORMAT = PL };
enum { PEN_KEEPS, PEN_MOVES, PEN_GONE };
enum { NO_TABLET, TABLET_READY, TABLET_REFUSED, TABLET_TAKEN };
enum { LONGEST_REPORT = 512 };
static const double PEN_HOLDS = 0.1;

typedef struct { const char *name; float wide, tall, most_x, most_y; uint32_t most_press, wait; } Tablet;
// `in` and `out` are the lengths of its reports, 0 for any. `asks` are texts the device must have: entries apart by \f,
// each three digits of an index and the texts it may be, apart by \n. `wake` are the steps that start it: sXX reads a
// text, fXX.. sends a feature report, oXX.. an output report.
typedef struct { uint16_t vendor, product, in, out; uint8_t format, skip; uint16_t tablet; const char *asks, *wake; } Seat;
typedef struct { uint32_t x, y, press; } Nib;
// What the player set: the area in mm, its middle, its turn in degrees and the share of pressure that is a press.
typedef struct { float wide, tall, x, y, turn, press; } Patch;

#include "tablets.h"

static uint32_t two(const uint8_t *r) { return r[0] | (uint32_t)r[1] << 8; }
static uint32_t three(const uint8_t *r) { return two(r) | (uint32_t)r[2] << 16; }

// The longest input and output report of a device, with the byte for its number, which is counted even when there is none.
static void report_sizes(const uint8_t *d, size_t len, uint32_t *in, uint32_t *out, bool *numbered) {
    static uint32_t bits[2][256];
    memset(bits, 0, sizeof bits);
    uint32_t size = 0, count = 0, id = 0, depth = 0, kept[8][3];
    *in = *out = 0;
    *numbered = false;
    for (size_t i = 0; i < len;) {
        uint8_t head = d[i++];
        if (head == 0xFE) {
            if (i >= len) break;
            i += 2u + d[i];
            continue;
        }
        size_t n = (head & 3) == 3 ? 4 : head & 3;
        if (i + n > len) break;
        uint32_t v = 0;
        for (size_t k = 0; k < n; k++) v |= (uint32_t)d[i + k] << (8 * k);
        i += n;
        switch (head & 0xFC) {
            case 0x74: size = v; break;
            case 0x94: count = v; break;
            case 0x84: id = v & 255; *numbered = true; break;
            case 0xA4: if (depth < 8) { kept[depth][0] = size; kept[depth][1] = count; kept[depth++][2] = id; } break;
            case 0xB4: if (depth) { size = kept[--depth][0]; count = kept[depth][1]; id = kept[depth][2]; } break;
            case 0x80: bits[0][id] += size * count; break;
            case 0x90: bits[1][id] += size * count; break;
        }
    }
    for (int k = 0; k < 256; k++) {
        if (bits[0][k]) *in = MAX(*in, (bits[0][k] + 7) / 8 + 1);
        if (bits[1][k]) *out = MAX(*out, (bits[1][k] + 7) / 8 + 1);
    }
}

// In a wanted text \1 is any digit, \2 the start, \3 the end, and \4 in front turns the answer round.
static bool text_fits(const char *want, size_t len, const char *text) {
    if (len && want[0] == 4) return !text_fits(want + 1, len - 1, text);
    bool start = len && want[0] == 2, end = len && want[len - 1] == 3;
    if (start) { want++; len--; }
    if (end) len--;
    size_t have = strlen(text);
    for (size_t at = 0; at + len <= have && (at == 0 || !start); at++) {
        size_t k = 0;
        while (k < len && (want[k] == 1 ? text[at + k] >= '0' && text[at + k] <= '9' : want[k] == text[at + k])) k++;
        if (k == len && (!end || at + len == have)) return true;
    }
    return false;
}

typedef bool (*Reads)(void *ctx, uint8_t index, char *out, size_t len);

static bool texts_fit(const char *asks, Reads reads, void *ctx) {
    while (*asks) {
        uint32_t index = (uint32_t)((asks[0] - '0') * 100 + (asks[1] - '0') * 10 + (asks[2] - '0'));
        asks += 3;
        char text[256] = "";
        bool fits = false, read = reads(ctx, (uint8_t)index, text, sizeof text);
        for (;;) {
            size_t n = strcspn(asks, "\n\f");
            fits = fits || (read && text_fits(asks, n, text));
            asks += n;
            if (*asks != '\n') break;
            asks++;
        }
        if (!fits) return false;
        if (*asks == '\f') asks++;
    }
    return true;
}

static const Seat *seat_of(uint32_t vendor, uint32_t product, uint32_t in, uint32_t out, Reads reads, void *ctx) {
    for (size_t i = 0; i < sizeof SEATS / sizeof *SEATS; i++) {
        const Seat *s = &SEATS[i];
        if (s->vendor == vendor && s->product == product && (!s->in || s->in == in) && (!s->out || s->out == out) && texts_fit(s->asks, reads, ctx)) return s;
    }
    return NULL;
}

// One step of waking a tablet: its kind and its bytes. Returns where the next one starts.
static const char *wake_step(const char *wake, char *kind, uint8_t *bytes, size_t *len) {
    while (*wake == ' ') wake++;
    if (!*wake) return NULL;
    *kind = *wake++;
    *len = 0;
    for (; wake[0] && wake[0] != ' ' && wake[1]; wake += 2) {
        int high = wake[0] <= '9' ? wake[0] - '0' : wake[0] - 'a' + 10, low = wake[1] <= '9' ? wake[1] - '0' : wake[1] - 'a' + 10;
        if (*len < LONGEST_REPORT) bytes[(*len)++] = (uint8_t)(high << 4 | low);
    }
    return wake;
}

static uint32_t pen_at(Nib *n, uint32_t x, uint32_t y, uint32_t press) {
    *n = (Nib){ x, y, press };
    return PEN_MOVES;
}

static uint32_t plain_pen(const uint8_t *r, Nib *n) { return pen_at(n, two(r + 2), two(r + 4), two(r + 6)); }

static uint32_t xp_pen(const uint8_t *r, size_t len, uint32_t mask, Nib *n) {
    plain_pen(r, n);
    n->press &= mask;
    if (len >= 12) {
        n->x |= (uint32_t)r[10] << 16;
        n->y |= (uint32_t)r[11] << 16;
    }
    return PEN_MOVES;
}

// Reads one report, its number first. `len` is the length of the longest one the tablet sends, `r` has zeros after a short one.
static uint32_t read_pen(const Seat *s, const uint8_t *r, size_t len, Nib *n) {
    if (len < (size_t)s->skip + 8) return PEN_KEEPS;
    r += s->skip;
    len -= s->skip;
    uint8_t b = r[1];
    switch (s->format) {
        case PLAIN: return plain_pen(r, n);
        case UCLOGIC: return b == 0xC0 ? PEN_GONE : b & 0x40 ? PEN_KEEPS : plain_pen(r, n);
        case UCLOGIC_TILT: return b & 0x40 ? PEN_KEEPS : plain_pen(r, n);
        case UCLOGIC_1: return b == 0xE0 && (r[3] == 0x01 || r[3] == 0x10) ? PEN_KEEPS : b & 0x40 ? plain_pen(r, n) : PEN_GONE;
        case UCLOGIC_2: return b == 0xE0 || b == 0xF0 ? PEN_KEEPS : plain_pen(r, n);
        case INSPIROY: return b == 0 ? PEN_GONE : b == 0xE0 || b == 0xE3 || b == 0xF1 || !(b & 0x80) ? PEN_KEEPS : plain_pen(r, n);
        case GIANO: return len < 10 || b == 0xF0 || b == 0xF1 || (b & 0x60) == 0x60 ? PEN_KEEPS : pen_at(n, two(r + 2) | (r[8] & 1u) << 16, two(r + 4) | (r[9] & 1u) << 16, two(r + 6));
        case XP_PEN:
        case XP_PEN_SOFT: return b == 0xC0 ? PEN_GONE : b == 0xB4 || b == 0xF2 || b == 0xF8 || b & 0x10 ? PEN_KEEPS : xp_pen(r, len, s->format == XP_PEN ? 0xFFFF : 0x1FFF, n);
        case XP_PEN_AUX: return b == 0xC0 ? PEN_GONE : b & 0x20 ? PEN_KEEPS : plain_pen(r, n);
        case XP_PEN_DECO: return b == 0xC0 ? PEN_GONE : b == 0xF0 ? PEN_KEEPS : xp_pen(r, len, 0xFFFF, n);
        case XP_PEN_2:
            if (b == 0xC0) return PEN_GONE;
            if ((b & 0xF0) != 0xA0 || len < 14) return PEN_KEEPS;
            xp_pen(r, len, 0x1FFF, n);
            n->press |= (r[13] & 1u) << 13;
            return PEN_MOVES;
        case INTUOS: return r[0] != 2 ? PEN_KEEPS : b & 0x40 ? plain_pen(r, n) : b == 0x80 ? PEN_GONE : PEN_KEEPS;
        case INTUOS_1:
            if ((r[0] != 2 && r[0] != 0x10) || len < 10) return PEN_KEEPS;
            if (b == 0x80) return PEN_GONE;
            if (!(b & 0x20) || (b & 0x0A) == 0x0A || (r[0] == 0x10 && b == 0x20)) return PEN_KEEPS;
            return pen_at(n, ((uint32_t)r[2] << 8 | r[3]) << 1 | (r[9] >> 1 & 1u), ((uint32_t)r[4] << 8 | r[5]) << 1 | (r[9] & 1u), (uint32_t)r[6] << 3 | (r[7] & 0xC0u) >> 5 | (b & 1u));
        case INTUOS_2: {
            uint32_t k = r[0] == 0x1E ? 1 : 0;
            return (r[0] != 0x10 && !k) || len < 10 + k ? PEN_KEEPS : pen_at(n, three(r + 2 + k), three(r + 5 + k), two(r + 8 + k));
        }
        case INTUOS_3:
            if (r[0] == 0x1E && len >= 11) return pen_at(n, three(r + 3), three(r + 6), two(r + 9));
            return r[0] == 0x1F && b == 1 && len >= 9 ? pen_at(n, two(r + 3), two(r + 5), two(r + 7)) : PEN_KEEPS;
        case BAMBOO: return r[0] != 2 || b & 0x40 ? PEN_KEEPS : !(b & 0x80) && !two(r + 2) && !two(r + 4) ? PEN_GONE : pen_at(n, two(r + 2), two(r + 4), b & 1 ? r[6] | (r[7] & 3u) << 8 : 0);
        case VEIKK: return b == 0x43 || !(r[2] & 0x20) || len < 11 ? PEN_KEEPS : pen_at(n, three(r + 3), three(r + 6), two(r + 9));
        case VEIKK_TILT: return b != 0x41 || len < 11 ? PEN_KEEPS : r[2] == 0xC0 ? PEN_GONE : pen_at(n, three(r + 3), three(r + 6), two(r + 9));
        case VEIKK_1: return r[0] == 3 || b != 0x41 || len < 9 ? PEN_KEEPS : r[2] == 0xC0 ? PEN_GONE : (r[2] & 0xF0) == 0xA0 ? plain_pen(r + 1, n) : PEN_KEEPS;
        case VEIKK_A15: return b == 0x43 || !(r[2] & 0x20) || len < 9 ? PEN_KEEPS : plain_pen(r + 1, n);
        case UCLOGIC_0: return b == 0xC0 ? PEN_GONE : b == 0xE0 && (r[3] == 0x01 || r[3] == 0x10) ? PEN_KEEPS : plain_pen(r, n);
        case KAMVAS: return b == 0xC0 ? PEN_GONE : b == 0xF0 || b == 0xF1 || (b & 0x60) == 0x60 || len < 9 ? PEN_KEEPS : pen_at(n, two(r + 2) | (r[4] & 1u) << 16, two(r + 5), two(r + 7));
        case XENCELABS: return (b & 0xF0) == 0xF0 || !(b & 0x20) ? PEN_KEEPS : plain_pen(r, n);
        case ACEPEN: return b != 0x41 || (r[2] & 0xF0) != 0xA0 || len < 9 ? PEN_KEEPS : plain_pen(r + 1, n);
        case GENIUS: return r[0] != 0x10 ? PEN_KEEPS : plain_pen(r, n);
        case GENIUS_2: return r[0] != 2 ? PEN_KEEPS : pen_at(n, two(r + 1), two(r + 3), r[5] & 4 ? two(r + 6) : 0);
        case LIFETEC: return r[0] != 2 ? PEN_KEEPS : pen_at(n, two(r + 1), two(r + 3), two(r + 6));
        case WOODPAD: return len < 12 || (r[9] & 3) != 3 ? PEN_KEEPS : pen_at(n, two(r + 1), two(r + 5), r[9] & 4 ? two(r + 10) : 0);
        case BOSTO: return r[0] == 4 ? PEN_KEEPS : r[0] == 1 && b & 0x10 ? plain_pen(r, n) : PEN_GONE;
        case ROBOT: return b != 0x42 ? PEN_GONE : len < 12 ? PEN_KEEPS : pen_at(n, two(r + 6), two(r + 8), two(r + 10));
        case FMA: return r[0] != 1 || len < 12 ? PEN_KEEPS : b & 0x20 ? plain_pen(r, n) : PEN_GONE;
        case BAMBOO_PAD: return r[0] != 0x10 || b != 1 || len < 9 ? PEN_KEEPS : plain_pen(r + 1, n);
        case PL: return !(b & 0x40) ? PEN_GONE : pen_at(n, (b & 3u) << 14 | (uint32_t)r[2] << 7 | r[3], (r[4] & 3u) << 14 | (uint32_t)r[5] << 7 | r[6], (uint32_t)(r[7] ^ 0x40) << 2 | (r[4] & 0x40u) >> 5 | (r[4] & 4u) >> 2);
        case XENX: return r[0] != 1 ? PEN_KEEPS : b ? plain_pen(r, n) : PEN_GONE;
    }
    return PEN_KEEPS;
}

// Where in the window the pen is, 0 to 1 both ways. An area without a size is the whole tablet, one without a middle sits
// in the middle, and one that hangs over the edge is moved back onto the tablet.
static void map_pen(const Tablet *t, Patch p, const Nib *n, float *x, float *y) {
    float wide = p.wide > 0.0f ? MIN(p.wide, t->wide) : t->wide, tall = p.tall > 0.0f ? MIN(p.tall, t->tall) : t->tall;
    float mid_x = MAX(wide / 2, MIN(t->wide - wide / 2, p.x > 0.0f ? p.x : t->wide / 2)), mid_y = MAX(tall / 2, MIN(t->tall - tall / 2, p.y > 0.0f ? p.y : t->tall / 2));
    float dx = (float)n->x / t->most_x * t->wide - mid_x, dy = (float)n->y / t->most_y * t->tall - mid_y;
    float turn = -p.turn * (float)M_PI / 180.0f, c = cosf(turn), s = sinf(turn);
    *x = MAX(0.0f, MIN(1.0f, (dx * c - dy * s) / wide + 0.5f));
    *y = MAX(0.0f, MIN(1.0f, (dx * s + dy * c) / tall + 0.5f));
}

// A press starts a little over the set pressure and ends a little under it, so that it does not flicker.
static bool pen_down(const Tablet *t, float press, const Nib *n, bool was) {
    float now = (float)n->press / (float)t->most_press, low = press - 0.02f, high = press + 0.02f;
    if (low < 0.0f) { low = 0.0f; high = 0.04f; }
    if (high > 1.0f) { low = 0.96f; high = 0.999f; }
    return was ? now > low : now > high;
}

static uint64_t tablet_told(uint32_t state, const Seat *seat, uint8_t *out, size_t len) {
    const char *text = state == TABLET_READY ? TABLETS[seat->tablet].name : state == TABLET_REFUSED ? "allow Input Monitoring" : state == TABLET_TAKEN ? "used by another driver" : "none found";
    size_t n = MIN(strlen(text), len);
    memcpy(out, text, n);
    return n;
}
