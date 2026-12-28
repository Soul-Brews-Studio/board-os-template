/* Tests of src/egg.c on this computer, with checkers for memory errors and undefined behaviour. "egg-test picture W H STAGE WORD" writes a PPM. */
#include "../src/egg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed, done;
static void check(int ok, const char *what) { done++; if (!ok) { failed++; printf("FAILED: %s\n", what); } }

static void word(const char *from, const char *want) {
    char to[EGG_WORD_MAX + 1];
    egg_word(to, from);
    check(!strcmp(to, want), want);
}

int main(int n, char **v) {
    if (n == 6 && !strcmp(v[1], "picture")) {
        int w = atoi(v[2]), h = atoi(v[3]);
        uint32_t *p = malloc((size_t)w * h * 4);
        egg_draw(p, w, h, atoi(v[4]), v[5]);
        printf("P6\n%d %d\n255\n", w, h);
        for (int i = 0; i < w * h; i++) { putchar(p[i] >> 16 & 255); putchar(p[i] >> 8 & 255); putchar(p[i] & 255); }
        free(p);
        return 0;
    }
    word(NULL, "HATCHED"); word("", "HATCHED"); word("___", "HATCHED"); word("\r\n", "HATCHED");
    word("first_light", "FIRST LIGHT"); word("Pi-3.0!", "PI-3.0!"); word("a%b", "A?B"); word("\xe0\xb9\x84", "???");
    word("pip\r\n", "PIP"); word("abcdefghijklmnopqrstuvwxyz", "ABCDEFGHIJKLMNOP");
    /* each size in memory of exactly that size: one pixel too far is an error of the checker */
    static const int size[][2] = {{1, 1}, {2, 3}, {3, 2}, {64, 48}, {480, 320}, {720, 1280}, {800, 480}, {1280, 720}, {1920, 1080}, {3000, 20}, {20, 3000}};
    for (unsigned i = 0; i < sizeof size / sizeof *size; i++)
        for (int stage = 0; stage < EGG_STAGES; stage++) {
            size_t bytes = (size_t)size[i][0] * size[i][1] * 4;
            uint32_t *a = malloc(bytes), *b = malloc(bytes);
            memset(a, 0xaa, bytes); memset(b, 0x55, bytes);
            egg_draw(a, size[i][0], size[i][1], stage, "WWWWWWWWWWWWWWWW");
            egg_draw(b, size[i][0], size[i][1], stage, "WWWWWWWWWWWWWWWW");
            check(!memcmp(a, b, bytes), "every pixel is drawn");
            free(a); free(b);
        }
    if (failed) printf("%d of %d FAILED\n", failed, done);
    else printf("all %d ok\n", done);
    return failed != 0;
}
