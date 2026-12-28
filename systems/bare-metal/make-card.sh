#!/usr/bin/env bash
# In the tool box: our program, its settings and the firmware become a card. The same files make the same card, byte by byte.
#   make-card.sh FOLDER-OF-CIRCLE
set -euo pipefail
. /lab/scripts/toolbox/card.sh
mkdir -p /work/bare-metal && cd /work/bare-metal
make -s -j"$(nproc)" -f /lab/src/bare/Makefile LAB=/lab CIRCLEHOME="$1" > make.log 2>&1 || { cat make.log; exit 1; }
mv kernel8*.img kernel8.img 2> /dev/null || true                # Circle calls it by its board
[ -s kernel8.img ] || { echo "there is no program" >&2; exit 1; }

tmp=$(mktemp -d -p /work) new=$tmp/card.img
trap 'rm -r "$tmp"' EXIT
mkdir "$tmp/card"
cp /opt/firmware/* kernel8.img "$tmp/card"
sed 's/$/\r/' /lab/systems/bare-metal/config.txt > "$tmp/card/config.txt"
printf '%s ' "$(words /lab/systems/bare-metal/cmdline.txt)" > "$tmp/card/cmdline.txt"        # without an end of line: it would belong to the word
sed 's/$/\r/' /lab/LICENSE > "$tmp/card/COPYING.txt"
licences "$tmp/card"
chmod 644 "$tmp"/card/*
touch -d @"$SOURCE_DATE_EPOCH" "$tmp"/card/*
truncate -s 64M "$new"
printf 'label: dos\nlabel-id: 0x45474721\n8192, , c, *\n' | sfdisk -q "$new"
partition=$new@@4M
mformat -i "$partition" -F -c 1 -T $((60 * 2048)) -h 16 -s 63 -H 8192 -N 45474721 -v EGG ::
mcopy -m -i "$partition" "$tmp"/card/* ::
finish "$new" bare-metal
