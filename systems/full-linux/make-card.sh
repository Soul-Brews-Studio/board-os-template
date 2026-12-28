#!/usr/bin/env bash
# In the tool box: the official Raspberry Pi OS Lite in, our card out. It edits both file systems inside the image file (mtools, debugfs), so it
# needs no root and no mount.  make-card.sh IMAGE.xz
set -euo pipefail
. /lab/scripts/toolbox/card.sh
tmp=$(mktemp -d -p /work) new=$tmp/card.img
trap 'rm -r "$tmp"' EXIT
xz -dc --memlimit-decompress=1GiB "$1" | dd of="$new" bs=1M conv=sparse iflag=fullblock status=none
boot=$new@@$(start_of "$new" 1) root="$new?offset=$(start_of "$new" 2)"

# ---- the second partition: the program, its service, and links that switch others off
do=$tmp/debugfs
put() { printf 'cd %s\nwrite %s %s\nsif %s mode 0100%s\ncd /\n' "$2" "$1" "$3" "$3" "$4" >> "$do"; }      # put FILE FOLDER NAME MODE
link() { printf 'symlink %s %s\n' "$1" "$2" >> "$do"; }
units=/etc/systemd/system
echo 'mkdir /opt/egg' > "$do"
put /work/egg/egg /opt/egg egg 755
put /lab/systems/full-linux/egg.service $units egg.service 644
link $units/multi-user.target.wants/egg.service $units/egg.service
sed '/^#/d; /^$/d' /lab/systems/full-linux/services-off.txt | while read -r unit _; do link "$units/$unit" /dev/null; done
# No accounts and settings from other files (cloud-init); and "/usr did not change since /etc and /var were made", which saves rebuilding the
# lists of libraries and hardware at the first start, see systemd-update-done.service(8)
echo 'made by board-os-template' > "$tmp/note"
put "$tmp/note" /etc/cloud cloud-init.disabled 644
echo '# made by board-os-template' > "$tmp/updated"
put "$tmp/updated" /etc .updated 644
put "$tmp/updated" /var .updated 644
# The first start gives the card a new number, and writes it into cmdline.txt and fstab, seconds apart. A power cut in between, and Linux
# never finds its partitions again. So both name the file systems, whose numbers stay
name() { blkid -p --offset "$(start_of "$new" "$1")" -s UUID -o value "$new"; }
by_name=(-e "s#PARTUUID=[0-9a-f]+-01\b#UUID=$(name 1)#" -e "s#PARTUUID=[0-9a-f]+-02\b#UUID=$(name 2)#")
debugfs -R "dump /etc/fstab $tmp/fstab.old" "$root" 2> /dev/null
sed -E "${by_name[@]}" "$tmp/fstab.old" > "$tmp/fstab"
[ "$(grep -c '^UUID=' "$tmp/fstab")" = 2 ] || { echo "fstab is not as expected" >&2; exit 1; }
printf 'cd /etc\nrm fstab\ncd /\n' >> "$do"
put "$tmp/fstab" /etc fstab 644
debugfs -w -f "$do" "$root" > "$tmp/log" 2>&1                  # it goes on after an error, and says so only here
if grep -vE '^debugfs|^Allocated inode|^$' "$tmp/log"; then echo "debugfs had errors, see above" >&2; exit 1; fi
e2fsck -fn "$root" > "$tmp/log" 2>&1 || { cat "$tmp/log" >&2; exit 1; }

# ---- the first partition: the words for Linux, and which driver makes the picture
mcopy -i "$boot" ::cmdline.txt "$tmp/cmdline.old" && mcopy -i "$boot" ::config.txt "$tmp/config.old"
{ sed -E "${by_name[@]}" -e 's/console=tty1 //' "$tmp/cmdline.old" | tr -d '\n'; echo " $(words /lab/systems/full-linux/cmdline.txt)"; } > "$tmp/cmdline.txt"
grep -q ' root=UUID=' "$tmp/cmdline.txt" || { echo "cmdline.txt is not as expected" >&2; exit 1; }
# Without the vc4 driver the firmware makes the picture, as on the other two systems and in the emulator. A program that wants the GPU takes
# this driver back, and then draws through /dev/dri
sed -E 's/^(dtoverlay=vc4-kms-v3d|display_auto_detect=1|disable_fw_kms_setup=1|max_framebuffers=2)$/#\1/' "$tmp/config.old" > "$tmp/config.txt"
[ "$(grep -c '^#dtoverlay=vc4-kms-v3d$' "$tmp/config.txt")" = 1 ] || { echo "config.txt is not as expected" >&2; exit 1; }
printf '\n# board-os-template\nframebuffer_depth=32\nframebuffer_ignore_alpha=1\nhdmi_force_hotplug=1\ndisable_splash=1\nboot_delay=0\n' >> "$tmp/config.txt"
licences "$tmp"
mcopy -o -i "$boot" "$tmp/cmdline.txt" "$tmp/config.txt" "$tmp/LICENCES.txt" ::
finish "$new" full-linux
