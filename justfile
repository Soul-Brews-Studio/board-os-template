# just --list
default: build prove

build *system:
    ./build {{system}}
run system *options:
    ./run {{system}} {{options}}
prove *system:
    ./prove {{system}}
test:
    ./build test
