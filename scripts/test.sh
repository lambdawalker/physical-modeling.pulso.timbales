#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Source/build-check
flags=(-O2 -std=c++20 -Wall -Wextra -Werror -ISource -ISource/vendor/pulso/common/include -fno-fast-math)
"${CXX:-g++}" "${flags[@]}" -DCHISPA_PORTABLE_UI Source/tests/engine.cpp -o Source/build-check/engine
"${CXX:-g++}" "${flags[@]}" Source/tests/execution.cpp -o Source/build-check/execution
Source/build-check/execution
Source/build-check/engine
"${CXX:-g++}" "${flags[@]}" -ISource/DPF/distrho/src Source/tests/buses.cpp -ldl -o Source/build-check/buses
Source/build-check/buses bin/Chispa.vst3/Contents/x86_64-linux/Chispa.so \
                         bin/ChispaMulti.vst3/Contents/x86_64-linux/ChispaMulti.so
if [[ -f Source/standalone/font.inc ]]; then
    "${CXX:-g++}" "${flags[@]}" -Wno-unused-function Source/tests/portable.cpp -o Source/build-check/portable
    Source/build-check/portable
fi

