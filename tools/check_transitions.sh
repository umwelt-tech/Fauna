#!/usr/bin/env bash
# An isolated sanitizer build of the DSP. First build the Release voicetest.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build-release
"${CXX:-c++}" -g -O1 -std=c++20 -fno-omit-frame-pointer -fsanitize=address,undefined,float-divide-by-zero \
    -fno-sanitize-recover=all -Isrc -I"$out/juce_binarydata_AnatomyData/JuceLibraryCode" \
    tests/Transitions.cpp src/{Fauna,AnimalBody,Singing,Lyrics,Mouth,Resonator,Exciter,Ensemble,Presets}.cpp \
    "$out/libAnatomyData.a" -o "$out/check_transitions"
bash tools/silent-test.sh "$out/check_transitions"
