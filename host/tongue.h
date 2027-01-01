// The words of the interface in other languages. Blood writes English; here a text is looked up just before it is drawn.
// A line of a list is the English text, a tab and the other text. In both, # stands for a number, * for any text and ~ for
// a text that is looked up as well, of which at least one has to be there; #2 is the second number, where a language wants another order. What is not in the list stays English.

enum { WORDS = 4096, SAID = 4096, LONGEST_WORD = 1024, WILD = 256, COUNTS = 12, PARTS_MOST = 3 };

typedef struct { const char *from, *to; uint32_t from_len, to_len; } Word;
typedef struct { uint64_t key; char *to; uint32_t len; bool known; } Said;

static struct { char *list; Word words[WORDS], wild[WILD]; uint32_t wilds, heard_len, language; Said heard[SAID]; } tongue;

static uint64_t word_hash(const char *s, size_t len) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < len; i++) h = (h ^ (uint8_t)s[i]) * 1099511628211ull;
    return h ? h : 1;
}

static void forget_heard(void) {
    for (uint32_t i = 0; i < SAID; i++) free(tongue.heard[i].to);
    memset(tongue.heard, 0, sizeof tongue.heard);
    tongue.heard_len = 0;
}

// The list stays in memory, and the words point into it.
static void learn(char *list) {
    forget_heard();
    free(tongue.list);
    memset(tongue.words, 0, sizeof tongue.words);
    tongue.wilds = 0;
    tongue.list = list;
    uint32_t n = 0;
    for (char *at = list; at && *at;) {
        char *end = at + strcspn(at, "\r\n"), *tab = memchr(at, '\t', (size_t)(end - at));
        if (tab && tab > at && end > tab + 1 && *at != '\t') {
            Word w = { at, tab + 1, (uint32_t)(tab - at), (uint32_t)(end - tab - 1) };
            if (memchr(at, '*', w.from_len) || memchr(at, '~', w.from_len)) {
                if (tongue.wilds < WILD) tongue.wild[tongue.wilds++] = w;
            } else if (n < WORDS * 3 / 4) {
                uint32_t i = (uint32_t)word_hash(w.from, w.from_len) % WORDS;
                while (tongue.words[i].from && !(tongue.words[i].from_len == w.from_len && !memcmp(tongue.words[i].from, w.from, w.from_len))) i = (i + 1) % WORDS;
                n += !tongue.words[i].from;
                tongue.words[i] = w;
            }
        }
        at = end + strspn(end, "\r\n");
    }
}

static bool is_figure(char c) { return c >= '0' && c <= '9'; }

typedef struct { const char *at; uint32_t len; } Figure;

// Takes the numbers out of a text and leaves # in their place. Says how long the rest is.
static size_t take_figures(const char *s, size_t len, char *out, Figure *all, uint32_t *n) {
    size_t to = 0;
    *n = 0;
    for (size_t i = 0; i < len;) {
        if (!is_figure(s[i])) {
            out[to++] = s[i++];
            continue;
        }
        size_t from = i++;
        while (i < len && (is_figure(s[i]) || ((s[i] == '.' || s[i] == ',' || s[i] == ':') && i + 1 < len && is_figure(s[i + 1])))) i++;
        if (*n < COUNTS) all[(*n)++] = (Figure){ s + from, (uint32_t)(i - from) };
        out[to++] = '#';
    }
    return to;
}

static size_t put_text(char *out, size_t to, const char *put, size_t len) {
    if (to + len > LONGEST_WORD) return to;
    memcpy(out + to, put, len);
    return to + len;
}

static const Word *find_word(const char *s, size_t len) {
    for (uint32_t i = (uint32_t)word_hash(s, len) % WORDS; tongue.words[i].from; i = (i + 1) % WORDS) if (tongue.words[i].from_len == len && !memcmp(tongue.words[i].from, s, len)) return &tongue.words[i];
    return NULL;
}

static uint32_t fill_word(const Word *w, const Figure *all, uint32_t n, const Figure *any, char *out) {
    size_t to = 0;
    uint32_t next = 0, next_any = 0, asked = 0, found = 0;
    for (uint32_t i = 0; i < w->to_len; i++) {
        char c = w->to[i];
        if (c != '#' && c != '*' && c != '~') {
            to = put_text(out, to, &c, 1);
            continue;
        }
        bool named = i + 1 < w->to_len && w->to[i + 1] >= '1' && w->to[i + 1] <= '9';
        uint32_t k = named ? (uint32_t)(w->to[++i] - '1') : c == '#' ? next++ : next_any++;
        if (k >= (c == '#' ? n : PARTS_MOST)) continue;
        Figure f = c == '#' ? all[k] : any[k];
        const Word *known = c == '~' ? find_word(f.at, f.len) : NULL;
        asked += c == '~';
        found += known != NULL;
        to = known ? put_text(out, to, known->to, known->to_len) : put_text(out, to, f.at, f.len);
    }
    return asked && !found ? 0 : (uint32_t)to;
}

static size_t figure_at(const char *s, const char *end) {
    const char *at = s;
    while (at < end && (is_figure(*at) || (at > s && (*at == '.' || *at == ',' || *at == ':') && at + 1 < end && is_figure(at[1])))) at++;
    return (size_t)(at - s);
}

// Lays a line with open places over a text. Each * and ~ takes as little as it can.
static bool fits(const char *p, const char *p_end, const char *s, const char *end, Figure *all, uint32_t n, Figure *any, uint32_t m) {
    for (; p < p_end; p++) {
        if (*p == '*' || *p == '~') {
            if (m == PARTS_MOST) return false;
            for (const char *to = s + 1; to <= end; to++) {
                if (p + 1 == p_end) to = end;
                any[m] = (Figure){ s, (uint32_t)(to - s) };
                if (s < end && fits(p + 1, p_end, to, end, all, n, any, m + 1)) return true;
            }
            return false;
        }
        size_t len = *p == '#' ? figure_at(s, end) : s < end && *s == *p;
        if (!len || (*p == '#' && n == COUNTS)) return false;
        if (*p == '#') all[n++] = (Figure){ s, (uint32_t)len };
        s += len;
    }
    return s == end;
}

static uint32_t translate(const char *s, size_t len, char *out) {
    const Word *w = find_word(s, len);
    Figure all[COUNTS] = { 0 }, any[PARTS_MOST] = { 0 };
    if (w) return fill_word(w, all, 0, any, out);
    char bare[LONGEST_WORD];
    uint32_t n = 0;
    size_t bare_len = take_figures(s, len, bare, all, &n);
    if (n && (w = find_word(bare, bare_len))) return fill_word(w, all, n, any, out);
    // A caption in capitals is the same word as one that only begins with a capital. Shorter ones are names of mods.
    bool loud = len > 4;
    for (size_t i = 0; i < len && loud; i++) loud = !(s[i] >= 'a' && s[i] <= 'z');
    if (loud) {
        bare[0] = s[0];
        for (size_t i = 1; i < len; i++) bare[i] = s[i] >= 'A' && s[i] <= 'Z' ? s[i] | 32 : s[i];
        if ((w = find_word(bare, len))) return fill_word(w, all, 0, any, out);
    }
    const Word *best = NULL;
    uint32_t most = 0;
    for (uint32_t i = 0; i < tongue.wilds; i++) {
        w = &tongue.wild[i];
        if (w->from_len > most && fits(w->from, w->from + w->from_len, s, s + len, all, 0, any, 0)) best = w, most = w->from_len;
    }
    return best && fits(best->from, best->from + best->from_len, s, s + len, all, 0, any, 0) ? fill_word(best, all, COUNTS, any, out) : 0;
}

// The text in the chosen language, when there is room for it. Returns its length, or 0 when it stays as it is.
uint64_t bc_spoken(const uint8_t *text, size_t len, uint8_t *out, size_t room) {
    if (!tongue.list || !len || len >= LONGEST_WORD || (text[0] == 0xE2 && len > 2 && text[1] == 0x81 && text[2] == 0xA0)) return 0;
    bool words = false;
    for (size_t i = 0; i < len && !words; i++) words = (text[i] | 32) >= 'a' && (text[i] | 32) <= 'z';
    if (!words) return 0;
    uint64_t key = word_hash((const char *)text, len);
    if (tongue.heard_len > SAID * 3 / 4) forget_heard();
    uint32_t i = (uint32_t)key % SAID;
    while (tongue.heard[i].known && tongue.heard[i].key != key) i = (i + 1) % SAID;
    Said *h = &tongue.heard[i];
    if (!h->known) {
        char to[LONGEST_WORD];
        uint32_t n = translate((const char *)text, len, to);
        *h = (Said){ key, n ? malloc(n) : NULL, n, true };
        if (n) memcpy(h->to, to, n);
        tongue.heard_len++;
    }
    if (h->len && h->len <= room) memcpy(out, h->to, h->len);
    return h->len;
}

enum { ENGLISH, SIMPLIFIED, TRADITIONAL, GERMAN, SPANISH, FRENCH, PORTUGUESE, RUSSIAN, JAPANESE, KOREAN, LANGUAGES };

static const char CHINESE_LIST[] = {
#embed "tongues/zh.txt"
    , 0
};
static const char GERMAN_LIST[] = {
#embed "tongues/de.txt"
    , 0
};
static const char SPANISH_LIST[] = {
#embed "tongues/es.txt"
    , 0
};
static const char FRENCH_LIST[] = {
#embed "tongues/fr.txt"
    , 0
};
static const char PORTUGUESE_LIST[] = {
#embed "tongues/pt.txt"
    , 0
};
static const char RUSSIAN_LIST[] = {
#embed "tongues/ru.txt"
    , 0
};
static const char JAPANESE_LIST[] = {
#embed "tongues/ja.txt"
    , 0
};
static const char KOREAN_LIST[] = {
#embed "tongues/ko.txt"
    , 0
};

static char *list_of(uint32_t language) {
    static const char *const all[LANGUAGES] = {
        [SIMPLIFIED] = CHINESE_LIST, [TRADITIONAL] = CHINESE_LIST, [GERMAN] = GERMAN_LIST, [SPANISH] = SPANISH_LIST, [FRENCH] = FRENCH_LIST,
        [PORTUGUESE] = PORTUGUESE_LIST, [RUSSIAN] = RUSSIAN_LIST, [JAPANESE] = JAPANESE_LIST, [KOREAN] = KOREAN_LIST,
    };
    return language < LANGUAGES && all[language] ? strdup(all[language]) : NULL;
}
