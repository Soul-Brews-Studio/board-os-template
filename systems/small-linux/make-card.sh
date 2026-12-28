#!/usr/bin/env bash
# In the tool box: OpenWrt's packages, our files and the egg become a card.
set -euo pipefail
. /lab/scripts/toolbox/card.sh
tmp=$(mktemp -d -p /work) new=$tmp/card.img
trap 'rm -r "$tmp"' EXIT
cp -r /lab/systems/small-linux/files "$tmp/files"
mkdir -p "$tmp/files/usr/bin" "$tmp/files/etc/rc.d" "$tmp/bin"
cp /work/egg/egg "$tmp/files/usr/bin/egg"
chmod 755 "$tmp/files/etc/init.d/egg" "$tmp/files/usr/bin/egg"
ln -s ../init.d/egg "$tmp/files/etc/rc.d/S11egg"
# "Keep the group" on a folder of this computer passes to every new folder in it, and would end up on the card
find /work/openwrt "$tmp" -type d -perm -2000 -exec chmod g-s {} +
make -C /work/openwrt image PROFILE=rpi-3 FILES="$tmp/files" BIN_DIR="$tmp/bin" PACKAGES="$(sed 's/#.*//' /lab/systems/small-linux/packages.txt | xargs)" \
  > /work/small-linux.log 2>&1 || { tail -40 /work/small-linux.log; exit 1; }
cp "$tmp"/bin/*.manifest /work/out/small-linux.packages
if grep -E '^(dnsmasq|dropbear|odhcpd)' /work/out/small-linux.packages; then echo "this package should be gone" >&2; exit 1; fi
gzip -dc "$tmp"/bin/*squashfs-factory.img.gz > "$new" 2> "$tmp/log" || [ $? = 2 ]     # OpenWrt puts notes behind the packed card, and gzip warns
boot=$new@@$(start_of "$new" 1)
mcopy -i "$boot" ::cmdline.txt "$tmp/cmdline.old"
root=$(grep -oE 'root=PARTUUID=[0-9a-f]+-02' "$tmp/cmdline.old")
echo "$root rootfstype=squashfs,ext4 rootwait $(words /lab/systems/small-linux/cmdline.txt)" > "$tmp/cmdline.txt"
printf '\n# board-os-template\n[all]\nframebuffer_depth=32\nframebuffer_ignore_alpha=1\nhdmi_force_hotplug=1\ndisable_splash=1\nboot_delay=0\n' > "$tmp/more"
mcopy -i "$boot" ::config.txt "$tmp/config.old"
cat "$tmp/config.old" "$tmp/more" > "$tmp/config.txt"
licences "$tmp"
mcopy -o -i "$boot" "$tmp/cmdline.txt" "$tmp/config.txt" "$tmp/LICENCES.txt" ::
finish "$new" small-linux
