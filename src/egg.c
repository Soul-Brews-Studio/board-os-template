#include "egg.h"

enum { NIGHT = 0x1d1b2a, MORNING = 0xfff1cf, SHELL = 0xf3e6d3, SHADE = 0xdcc8ae, CRACK = 0x4a3b36, CHICK = 0xffc93c, BEAK = 0xf07f2e, INK = 0x3a2a24 };

/* The letters: 7 lines of 5 dots, the highest bit on the left */
static const struct { char c; uint8_t line[7]; } letters[] = {
    {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'C', {14, 17, 16, 16, 16, 17, 14}},
    {'D', {30, 17, 17, 17, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}}, {'F', {31, 16, 16, 30, 16, 16, 16}},
    {'G', {14, 17, 16, 23, 17, 17, 14}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}},
    {'J', {7, 2, 2, 2, 2, 18, 12}},      {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
    {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 25, 21, 19, 17, 17, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}},
    {'P', {30, 17, 17, 30, 16, 16, 16}}, {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
    {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},       {'U', {17, 17, 17, 17, 17, 17, 14}},
    {'V', {17, 17, 17, 17, 17, 10, 4}},  {'W', {17, 17, 17, 21, 21, 27, 17}}, {'X', {17, 17, 10, 4, 10, 17, 17}},
    {'Y', {17, 17, 10, 4, 4, 4, 4}},     {'Z', {31, 1, 2, 4, 8, 16, 31}},     {'0', {14, 17, 19, 21, 25, 17, 14}},
    {'1', {4, 12, 4, 4, 4, 4, 14}},      {'2', {14, 17, 1, 2, 4, 8, 31}},     {'3', {31, 2, 4, 2, 1, 17, 14}},
    {'4', {2, 6, 10, 18, 31, 2, 2}},     {'5', {31, 16, 30, 1, 1, 17, 14}},   {'6', {6, 8, 16, 30, 17, 17, 14}},
    {'7', {31, 1, 2, 4, 8, 8, 8}},       {'8', {14, 17, 17, 14, 17, 17, 14}}, {'9', {14, 17, 17, 15, 1, 2, 12}},
    {'-', {0, 0, 0, 31, 0, 0, 0}},       {'.', {0, 0, 0, 0, 0, 12, 12}},      {'!', {4, 4, 4, 4, 4, 0, 4}},
    {' ', {0, 0, 0, 0, 0, 0, 0}},        {'?', {14, 17, 1, 2, 4, 0, 4}},      /* the last one stands for all others */
};
enum { LETTERS = sizeof letters / sizeof *letters };

static int find(char c) {
    int i = 0;
    while (i < LETTERS - 1 && letters[i].c != c) i++;
    return i;
}

void egg_word(char to[EGG_WORD_MAX + 1], const char *from) {
    int n = 0, ink = 0;
    for (; from && *from && n < EGG_WORD_MAX; from++) {
        char c = *from;
        if (c == '\r' || c == '\n') break;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == '_') c = ' ';
        to[n] = letters[find(c)].c;
        ink |= to[n++] != ' ';
    }
    if (!ink)
        for (n = 0; n < 7; n++) to[n] = "HATCHED"[n];
    to[n] = 0;
}

/* The shorter side of the monitor is 1000 units long, and 0,0 is its middle */
static int oval(int64_t x, int64_t y, int64_t rx, int64_t ry) { return x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry; }
static int egg(int x, int y) { return oval(x, y + 40, 215, y < -40 ? 300 : 235); }
static int teeth(int x) {                                        /* the line of the crack: up and down, every 80 units */
    int a = (x + 4000) % 80;
    return (a < 40 ? a : 80 - a) - 20;
}

static uint32_t look(int x, int y, int stage) {
    uint32_t shell = oval(x + 45, y + 75, 165, 215) ? SHELL : SHADE;
    int crack = y - teeth(x);
    if (stage < 2) {
        if (!egg(x, y)) return NIGHT;
        return stage == 1 && crack > -7 && crack < 7 ? CRACK : shell;
    }
    if (egg(x, y) && crack > 40) return shell;
    if (egg(x, y + 45) && y + 45 - teeth(x) < -190) return shell; /* the other half is a hat now */
    if (oval(x - 62, y + 95, 17, 21) || oval(x + 62, y + 95, 17, 21)) return INK;
    if ((x < 0 ? -x : x) * 24 + (y + 52 < 0 ? -y - 52 : y + 52) * 36 <= 24 * 36) return BEAK;
    if (oval(x, y + 60, 178, 185)) return CHICK;
    return MORNING;
}

void egg_draw(uint32_t *pixels, int width, int height, int stage, const char *word) {
    int side = width < height ? width : height;
    for (int py = 0; py < height; py++)
        for (int px = 0; px < width; px++)
            pixels[(int64_t)py * width + px] = look((int)((2 * (int64_t)px + 1 - width) * 500 / side), (int)((2 * (int64_t)py + 1 - height) * 500 / side), stage);
    if (stage < 2) return;

    char shown[EGG_WORD_MAX + 1];
    int n = 0;
    egg_word(shown, word);
    while (shown[n]) n++;
    int dots = 6 * n - 1, dot = side * 13 / 1000, room = width * 9 / 10 / dots;
    if (dot > room) dot = room;
    if (dot < 1) return;                                         /* a monitor too small for words */
    int left = (width - dots * dot) / 2, top = (int)(height / 2 + (int64_t)side * 290 / 1000);
    for (int i = 0; i < n; i++)
        for (int y = 0; y < 7 * dot; y++)
            for (int x = 0; x < 5 * dot; x++) {
                int px = left + i * 6 * dot + x, py = top + y;
                if (letters[find(shown[i])].line[y / dot] >> (4 - x / dot) & 1 && px >= 0 && px < width && py < height)
                    pixels[(int64_t)py * width + px] = INK;
            }
}
