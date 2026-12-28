# Licences

The code of this template is under the GNU General Public License, version 3 or (at your option) any later version: see `LICENSE`.
"Raspberry Pi" is a trademark of Raspberry Pi Ltd. They have nothing to do with this.

| On the card | Licence | Source |
|---|---|---|
| the egg: our program and its letters | GPL-3.0-or-later | this repository |
| **full-linux:** Raspberry Pi OS Lite, 2026-12-24 | many; each package has its own in `/usr/share/doc` | https://www.raspberrypi.com/software/operating-systems/ |
| **small-linux:** OpenWrt 25.12.7 | GPL-2.0 and others, by package | https://openwrt.org |
| **bare-metal:** Circle 51.1.1 | GPL-3.0-or-later; some of its files name GPL version 2 | https://github.com/rsta2/circle at `20bc3101116de089a9a6deb6d5d909725cbf26be`, not changed |
| **full-linux, small-linux:** glibc, linked into the egg | LGPL-2.1-or-later | https://www.gnu.org/software/libc/ |
| the firmware of the Raspberry Pi | `LICENCE.broadcom`: only for use with a Raspberry Pi | https://github.com/raspberrypi/firmware |

**Before a finished card is given to others,** somebody has to read this again for that card. For bare-metal one question is open: whether
Circle's files under GPL version 2 may be in a program under version 3. Until it has an answer, give away the source, not the card.
