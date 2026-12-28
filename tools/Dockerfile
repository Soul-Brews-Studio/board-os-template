# The tool box of board-os-template: everything that makes the three cards and tries them. Nothing gets installed on the host.
# Every download has its checksum here.
FROM debian:trixie-slim@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979 AS debian

# Arm's own compiler for programs without an operating system, the one Circle is made with
FROM debian AS arm
RUN apt-get update && apt-get install -y --no-install-recommends xz-utils
ADD --checksum=sha256:66f7ce7c1bf662f589a4caf440812375f3cd8000a033ccf0971127a0726d6921 \
    https://developer.arm.com/-/media/Files/downloads/gnu/15.2.rel1/binrel/arm-gnu-toolchain-15.2.rel1-x86_64-aarch64-none-elf.tar.xz /src/
RUN mkdir /opt/arm && tar xf /src/arm-gnu-toolchain-*.tar.xz -C /opt/arm --strip-components=1 \
 && rm -rf /opt/arm/share /opt/arm/bin/*gdb* /opt/arm/bin/*gfortran* /opt/arm/aarch64-none-elf/lib/ilp32 /opt/arm/lib/gcc/aarch64-none-elf/*/ilp32

# bare-metal: the firmware of the Raspberry Pi 3, as published by Raspberry Pi. The two Linux systems bring their own
FROM scratch AS firmware
ADD --chmod=644 --checksum=sha256:c7283ff51f863d93a275c66e3b4cb08021a5dd4d8c1e7acc47d872fbe52d3d6b \
    https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/LICENCE.broadcom /
ADD --chmod=644 --checksum=sha256:4948532b1c5b60935388301715154ad8d3ed394727568d830ea883468a3f5ef9 \
    https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/bootcode.bin /
ADD --chmod=644 --checksum=sha256:14d54df30f437e2120dd99f81ae0427ad033a7ed258e20b366a5ffcff5633e35 \
    https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/start.elf /
ADD --chmod=644 --checksum=sha256:bf23063135feaba121b2a8340cc1d25425d921551c8cb3446efd21f3aa50f396 \
    https://raw.githubusercontent.com/raspberrypi/firmware/0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68/boot/fixup.dat /

FROM debian
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      qemu-system-arm qemu-utils mtools e2fsprogs fdisk xz-utils python3 python3-pil \
      gcc g++ libc6-dev gcc-aarch64-linux-gnu libc6-dev-arm64-cross \
      device-tree-compiler make gawk unzip bzip2 zstd curl wget file patch perl rsync ca-certificates \
 && rm -rf /var/lib/apt/lists/*
COPY --from=arm /opt/arm /opt/arm
COPY --from=firmware / /opt/firmware
ENV PATH=/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin HOME=/tmp MTOOLS_SKIP_CHECK=1
WORKDIR /lab
