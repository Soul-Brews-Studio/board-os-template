# The list of what you can do
_list:
    @just --list --unsorted

# Make the cards: all, or full-linux, small-linux, bare-metal
build system="all":
    ./build {{system}}

# Start a card in the emulated Pi, for example: just run small-linux --word HELLO
run system *options:
    ./run {{system}} {{options}}

# The complete proof in the emulator: all three, or the ones you name
prove *systems:
    ./prove {{systems}}

# The tests of the picture, on this computer
test:
    ./build test

# How fast this computer makes the cards, each from nothing. Downloads do not count
bench rounds="2":
    ./bench {{rounds}}
