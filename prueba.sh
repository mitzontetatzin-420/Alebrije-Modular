#!/bin/bash
# Compila y corre las pruebas del motor sin JUCE
cd "$(dirname "$0")"; C=/home/claude/teponaztli/build
g++ -std=c++20 -O2 -fno-math-errno -Wall -ISource Source/motor/*.cpp Tests/t_motor.cpp -I/home/claude/deps/Catch2/src -I$(dirname $(dirname $(find $C -name catch_user_config.hpp | head -1))) $(find $C -name 'libCatch2Main*.a') $(find $C -name 'libCatch2.a') -o /tmp/ale_t 2>&1 | grep -E "error|warning" | head; /tmp/ale_t "$@" 2>&1
