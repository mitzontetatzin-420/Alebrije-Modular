#!/bin/bash
# Compila y corre las pruebas. Uso: ./build.sh [objetivo]
cd "$(dirname "$0")"; D=/home/claude/deps; X=""; [ -d $D/JUCE8 ] && X="-DFETCHCONTENT_SOURCE_DIR_JUCE=$D/JUCE8 -DFETCHCONTENT_SOURCE_DIR_CATCH2=$D/Catch2"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release $X >build.log 2>&1 || { tail -20 build.log; exit 1; }
ninja -C build "${1:-AleTests}" >build.log 2>&1 || { grep -E "error|Error" build.log | head -20; echo "NO COMPILA"; exit 1; }
