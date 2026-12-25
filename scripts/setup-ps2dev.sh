#!/bin/bash
# Installs the PS2 toolchain that OPL Evolution is tested with, on x86-64 Linux.
# Needs root and a running Docker daemon. The image is used only as a download:
# the build itself runs on the host, which needs make, git, python3 with PyYAML, and zip.
# Afterwards run:  source scripts/ps2env.sh && make evolution
set -euo pipefail

# ps2dev/ps2dev:latest on 2026-12-25 (EE GCC 15.2.0). Change it on purpose only,
# and record the new ELF sizes in docs/DEVELOPMENT_STATUS.md.
IMAGE="ps2dev/ps2dev@sha256:5cc2274c1643a09865c0ca33a5e76b92bac233c41bb35838f545de19e5d814ff"
DEST=/usr/local/ps2dev
MUSL=/opt/ps2dev-musl

if [ -e "$DEST" ]; then
    echo "$DEST exists already. Remove it first to install again."
    exit 1
fi

docker pull -q "$IMAGE"
container=$(docker create "$IMAGE")
trap 'docker rm "$container" > /dev/null' EXIT
docker cp -q "$container:/usr/local/ps2dev" "$DEST"

# The image is Alpine, so its programs need the musl loader and a few libraries.
if [ ! -e /lib/ld-musl-x86_64.so.1 ]; then
    mkdir -p "$MUSL"
    docker export "$container" | tar -x -C "$MUSL" lib/ld-musl-x86_64.so.1 usr/lib
    cp "$MUSL/lib/ld-musl-x86_64.so.1" /lib/
    ln -sf ld-musl-x86_64.so.1 /lib/libc.musl-x86_64.so.1
    echo "$MUSL/usr/lib" > /etc/ld-musl-x86_64.path
fi

"$DEST/ee/bin/mips64r5900el-ps2-elf-gcc" --version | head -1
