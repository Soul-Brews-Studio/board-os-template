#!/usr/bin/env bash
# In the tool box: the egg for Linux on the Pi, and its tests and pictures for this computer. Into /work/egg
set -euo pipefail
mkdir -p /work/egg && cd /work/egg
warn=(-std=gnu11 -Wall -Wextra -Werror)
# -static: no library of the card is needed, so the same file runs on Raspberry Pi OS and on OpenWrt.
# 843419: a fault of the processor of a Raspberry Pi 3 that the linker has to keep away from
aarch64-linux-gnu-gcc "${warn[@]}" -O2 -mcpu=cortex-a53 -static -Wl,--fix-cortex-a53-843419 -s -o egg /lab/src/linux/main.c /lab/src/egg.c
gcc "${warn[@]}" -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -static-libasan -o egg-test /lab/src/test/egg.c /lab/src/egg.c
