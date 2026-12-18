#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p out
if [[ -n "${DEPS:-}" ]]; then
    cp "$DEPS/linux/libSDL2-2.0.so" out/libSDL2-2.0.so.0
    cp "$DEPS/SDL/LICENSE.txt" out/SDL-LICENSE.txt
    flags=(-I"$DEPS/SDL/include" -l:libcairo.so.2 -Lout -l:libSDL2-2.0.so.0 '-Wl,-rpath,$ORIGIN')
else
    read -ra flags <<<"$(pkg-config --cflags --libs cairo sdl2)"
fi
"${CXX:-g++}" -O2 -std=c++20 -I../vendor -Wall -Wextra main.cpp "${flags[@]}" -o out/Chispa
