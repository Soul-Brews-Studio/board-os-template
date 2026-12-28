/* The one program of this template: an egg that hatches, and a word. It knows no board and no system: it only fills pixels.
 * Replace egg.c with your own picture and keep these two functions, then all three systems show it. */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define EGG_STAGES 3       /* 0: an egg in the dark. 1: a crack. 2: hatched, in the light, with the word */
#define EGG_WORD_MAX 16

/* What can be shown of a word: letters become capitals, "_" becomes a space, anything unknown "?". Nothing left: "HATCHED". */
void egg_word(char to[EGG_WORD_MAX + 1], const char *from);

/* Fills width x height pixels, 0x00RRGGBB, line after line. Whole numbers only: every compiler draws the same. */
void egg_draw(uint32_t *pixels, int width, int height, int stage, const char *word);

#ifdef __cplusplus
}
#endif
