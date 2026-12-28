# Read by the three make-card.sh: what they have in common.
# shellcheck shell=bash
umask 022
export SOURCE_DATE_EPOCH=1767225600 TZ=UTC LC_ALL=C

start_of() {                                                   # start_of IMAGE N: where partition N (from 1) begins, in bytes
  sfdisk -J "$1" | python3 -Ic 'import json, sys; print(json.load(sys.stdin)["partitiontable"]["partitions"][int(sys.argv[1]) - 1]["start"] * 512)' "$2"
}
words() { sed 's/#.*//' "$1" | xargs; }                        # a cmdline.txt with comments becomes the one line that the Pi wants
licences() {                                                   # licences FOLDER: what the card says about itself
  { cat /lab/LICENCES.md; printf '\nThis card was made from commit %s.\n' "$COMMIT"; } | sed 's/$/\r/' > "$1/LICENCES.txt"
}
finish() {                                                     # finish IMAGE NAME
  mv "$1" "/work/out/$2.img"
  (cd /work/out && sha256sum "$2.img" | tee "$2.sha256" && stat -c '%s bytes' "$2.img")
}
