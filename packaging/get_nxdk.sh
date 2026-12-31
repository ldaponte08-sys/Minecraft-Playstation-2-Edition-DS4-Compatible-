#!/bin/sh
set -e
[ $# = 1 ] || { echo "usage: packaging/get_nxdk.sh FOLDER" >&2; exit 1; }
git clone -q https://github.com/XboxDev/nxdk.git "$1"
cd "$1"
git checkout -q 112f0f4a52076a6db1f8f67c6ca7b118cc9341e9
git submodule update -q --init --recursive --depth 1
export NXDK_DIR="$PWD" PATH="$PWD/bin:$PATH"
for sample in sdl_gamecontroller hello++; do   # building a sample builds the libraries it links
    make -C samples/$sample -j"$(nproc)" >> build.log 2>&1 || { tail -40 build.log; exit 1; }
done
make -j"$(nproc)" vp20compiler >> build.log 2>&1 || { tail -40 build.log; exit 1; }
ls lib/libc++.lib lib/SDL2.lib lib/png.lib lib/zlib.lib tools/cxbe/cxbe tools/vp20compiler/vp20compiler
