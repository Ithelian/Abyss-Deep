#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-ui
clang -O2 -Isrc/core -c src/core/font_gen.c -o build-ui/font.o
clang++ -O2 -std=gnu++17 -Isrc -Isrc/core -Iinclude -c src/core/gfx.cpp -o build-ui/gfx.o
clang++ -O2 -std=gnu++17 -fobjc-arc -Isrc -Isrc/core -Iinclude tools/bake.mm build-ui/{gfx,font}.o -framework Cocoa -framework CoreText -o build-ui/bake
python3 tools/bake.py
