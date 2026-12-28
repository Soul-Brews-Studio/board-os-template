// The egg without an operating system: Circle starts the board, asks the firmware for a picture, and that is all there is.
#include "../egg.h"
#include <circle/actled.h>
#include <circle/bcmframebuffer.h>
#include <circle/devicenameservice.h>
#include <circle/koptions.h>
#include <circle/logger.h>
#include <circle/serial.h>
#include <circle/startup.h>
#include <circle/timer.h>

int main(void) {
    CActLED led;
    CKernelOptions options;                                      // cmdline.txt of the card
    CDeviceNameService names;
    CSerialDevice serial;
    CLogger logger(options.GetLogLevel());
    if (serial.Initialize(115200)) logger.Initialize(&serial);   // Circle's own faults are told here, too: without it, it stops in silence
    CBcmFrameBuffer screen(options.GetWidth(), options.GetHeight(), 32);      // without a size in cmdline.txt: that of the monitor
    if (!screen.Initialize() || screen.GetDepth() != 32) {
        logger.Write("egg", LogError, "no picture from the firmware");
        for (;;) led.Blink(3);                                   // three short lights: the only sign on a board without a monitor
    }
    unsigned width = screen.GetWidth(), height = screen.GetHeight(), line = screen.GetPitch() / 4;
    u32 *shown = (u32 *) (uintptr) screen.GetBuffer(), *picture = new u32[width * height];
    const char *word = options.GetAppOptionString("word");

    for (int stage = 0; stage < EGG_STAGES; stage++) {
        egg_draw(picture, width, height, stage, word);
        for (unsigned y = 0; y < height; y++)
            for (unsigned x = 0; x < width; x++) shown[y * line + x] = picture[y * width + x] | 0xff000000;
        logger.Write("egg", LogNotice, "stage %d of %d, %ux%u, 32 bits", stage + 1, EGG_STAGES, width, height);
        if (stage < EGG_STAGES - 1) CTimer::SimpleMsDelay(1000);
    }
    led.On();                                                    // the first light
    halt();                                                      // your program goes on here
    return EXIT_HALT;
}
