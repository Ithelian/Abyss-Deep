#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-preview
cd build-preview
src=../src
clang -O2 -I$src/core -c $src/core/font_gen.c -o font.o
clang++ -std=gnu++17 -O2 -DTANK_NO_CARTOON -I$src -I../include -c $src/core/{abyss,gfx,pages,type,tank}.cpp
clang++ -std=gnu++17 -O2 -fobjc-arc -I$src -I../include ../mac/Preview.mm abyss.o gfx.o pages.o type.o tank.o font.o -framework Cocoa -framework CoreText -o Preview
./Preview --test
./Preview --samples
