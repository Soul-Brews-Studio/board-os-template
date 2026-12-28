# board-os-template 🐣

A new system for a Raspberry Pi 3 starts here: three ways to make one, and the same small program on each. It shows an egg, the egg
cracks, and out comes a chick with a word below it.

| Folder | What it is | Take it when |
|---|---|---|
| `full-linux/` | Raspberry Pi OS Lite | you need packages, SSH, many programs |
| `small-linux/` | OpenWrt | one device with one job. **Begin here if you do not know** |
| `bare-metal/` | no system at all, only [Circle](https://github.com/rsta2/circle) and your program | it has to start at once, and you want all of the board |

**Where it was seen: in the emulator only.** No card of this template has been in a real Raspberry Pi yet.

## Start

You need docker with buildx, git, curl and a 64-bit x86 computer. Nothing gets installed on it.

```sh
./build small-linux      # .work/out/small-linux.img
./run small-linux        # an emulated Pi with this card; its monitor is .work/run/small-linux/shown.png
./prove small-linux      # all that this template claims about it
```

Without a name, `./build` and `./prove` do all three. With [just](https://just.systems), `just` lists every command, and `just bench` measures
how fast your computer makes the cards. `./build-with USER@HOST` shares the work with a second computer.

## Make it yours

1. Copy the repository ("Use this template" on GitHub) and delete the two folders you do not need, with their part in `build`.
2. Change `word=HATCHED` in `cmdline.txt` of your folder, build, run. Now you know that your change arrives.
3. Put your own picture into `src/egg.c`. It gets pixels, a size and a stage, and knows nothing of the board. The tests of `prove`
   compare the monitor of the Pi with what this same file draws on your computer, so they go on working.
4. What comes after the picture starts at the line "your program goes on here", in `src/linux/main.c` or `src/bare/main.cpp`.
5. When it needs more than a picture, look how the others did it:

| You need | Look at |
|---|---|
| full Linux: encryption, SSH, Wi-Fi | [rpi-vnc-boot](https://github.com/Soul-Brews-Studio/rpi-vnc-boot) |
| small Linux: Wi-Fi, USB, touch displays, a Pi 4 on the same card | [rpi-vnc-openwrt](https://github.com/Soul-Brews-Studio/rpi-vnc-openwrt) |
| bare metal: network, USB, Wi-Fi, a desktop | [rpi-vnc-baremetal](https://github.com/Soul-Brews-Studio/rpi-vnc-baremetal) |
| bare metal: sound, microphone, all four cores | [flow-os-pi](https://github.com/Soul-Brews-Studio/flow-os-pi) |

## What is where

| | |
|---|---|
| `src/egg.c` | the picture, the same for all three |
| `src/linux/`, `src/bare/` | how it gets to the monitor |
| `FOLDER/cmdline.txt` | the settings, with comments. On the card it is one line, and a person can change it on any computer |
| `FOLDER/make-card.sh` | makes the card, without root |
| `tools/pi.py` | the emulated Pi, and the comparison |
| `test/egg.c` | tests of the picture |

## Things we learned the hard way

- **OpenWrt is a router.** As it comes, it gives out addresses at 192.168.1.1 and lets root in without a password. This card asks for an
  address like any guest, has no SSH, and no shell for a keyboard at the monitor. The serial cable has one, for root, without a password: who
  can put a cable onto the board can also take the card. See `small-linux/packages.txt` and `files/etc/inittab` before you change that.
- **Raspberry Pi OS renumbers its card at the first start.** A power cut in the wrong second, and it never starts again. So this card
  finds its partitions by the numbers of the file systems.
- **The Pi 3 has a fault in its processor** (erratum 843419). The linker has to be told, and here it is.
- **Passed in the emulator is not proven on the board.** The emulator has no firmware, no real monitor and another speed. Say with every
  result where you saw it.

## On a real card

`.work/out/*.img` goes onto an SD card with Raspberry Pi Imager ("Use custom"). It erases the card.

If the monitor stays black: a serial cable (3.3 V) on GPIO 14 and 15, 115200 baud. With `bare-metal` the green light helps, too. Three
short lights: the firmware gave no picture. On all the time: the program came to its end, and the fault is between the Pi and the monitor.

## Licence

GPL-3.0-or-later. What else is on the cards: [LICENCES.md](LICENCES.md). Read it before you give a finished card to somebody.
