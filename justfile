# The list of what you can do
_list:
    @just --list --unsorted

# Make the cards: all at once, or only full-linux, small-linux, bare-metal
build system="all":
    scripts/build {{system}}

# The same with a second computer: just build-with USER@HOST [FOLDER]
build-with host *folder:
    scripts/build-with {{host}} {{folder}}

# Start a card in the emulated Pi, for example: just run small-linux --word HELLO
run system *options:
    scripts/run {{system}} {{options}}

# The complete proof in the emulator: all three, or the ones you name
prove *systems:
    scripts/prove {{systems}}

# The tests of the picture, on this computer
test:
    scripts/build test

# How fast this computer makes the cards, each from nothing. Downloads do not count
bench rounds="2":
    scripts/bench {{rounds}}
