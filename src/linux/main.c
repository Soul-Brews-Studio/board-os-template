/* The egg on Linux, the same program for full-linux and small-linux. It is linked with everything it needs, so it runs on both.
 * It draws into the picture that the firmware of the Pi has set up: /dev/fb0. */
#include "../egg.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

static void rest(long ms) { nanosleep(&(struct timespec){ms / 1000, ms % 1000 * 1000000}, NULL); }

static void stop(const char *what) {                             /* whoever has started us does it again */
    fprintf(stderr, "egg: %s: %s\n", what, strerror(errno));
    exit(1);
}

/* "word=..." in /proc/cmdline, which is cmdline.txt of the card. The last one counts */
static const char *word_of_card(void) {
    static char line[4096];
    const char *word = NULL;
    FILE *f = fopen("/proc/cmdline", "r");
    if (f && fgets(line, sizeof line, f))
        for (char *save, *w = strtok_r(line, " \n", &save); w; w = strtok_r(NULL, " \n", &save))
            if (!strncmp(w, "word=", 5)) word = w + 5;
    if (f) fclose(f);
    return word;
}

static uint32_t channel(uint32_t value, struct fb_bitfield to) { return value >> (8 - to.length) << to.offset; }

int main(void) {
    int fd;
    while ((fd = open("/dev/fb0", O_RDWR | O_CLOEXEC)) < 0) rest(50);
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &v) || ioctl(fd, FBIOGET_FSCREENINFO, &f)) stop("size of the screen");
    if ((v.bits_per_pixel != 32 && v.bits_per_pixel != 16) || !v.red.length || v.red.length > 8 || v.green.length > 8 || v.blue.length > 8) {
        fprintf(stderr, "egg: a screen with %u bits for a pixel is not known here\n", v.bits_per_pixel);
        return 1;
    }
    uint8_t *screen = mmap(NULL, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (screen == MAP_FAILED) stop("the screen");
    uint32_t *picture = malloc((size_t)v.xres * v.yres * 4);
    if (!picture) stop("memory");
    const char *word = word_of_card();

    for (int stage = 0; stage < EGG_STAGES; stage++) {
        egg_draw(picture, (int)v.xres, (int)v.yres, stage, word);
        for (uint32_t y = 0; y < v.yres; y++) {
            uint8_t *line = screen + (size_t)(y + v.yoffset) * f.line_length + (size_t)v.xoffset * v.bits_per_pixel / 8;
            for (uint32_t x = 0; x < v.xres; x++) {
                uint32_t p = picture[(size_t)y * v.xres + x];
                uint32_t to = channel(p >> 16 & 255, v.red) | channel(p >> 8 & 255, v.green) | channel(p & 255, v.blue);
                if (v.bits_per_pixel == 32) ((uint32_t *)line)[x] = to;
                else ((uint16_t *)line)[x] = (uint16_t)to;
            }
        }
        printf("egg: stage %d of %d, %ux%u, %u bits\n", stage + 1, EGG_STAGES, v.xres, v.yres, v.bits_per_pixel);
        fflush(stdout);
        if (stage < EGG_STAGES - 1) rest(1000);
    }
    for (;;) pause();                                            /* your program goes on here */
}
