#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build-preview
cd build-preview
src=../src
clang -O2 -I$src/core -c $src/core/font_gen.c -o font.o
clang++ -O1 -g -fsanitize=address,undefined -std=gnu++17 -DTANK_NO_CARTOON -I$src -I../include ../mac/stress.cpp $src/core/{abyss,gfx,pages,type,tank}.cpp font.o -o stress
./stress
