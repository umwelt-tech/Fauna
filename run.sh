#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
executable=build-release/Fauna_artefacts/Release/Standalone/Fauna
if [[ ! -x "$executable" ]]; then
    export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
    cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build-release --target Fauna_Standalone Fauna_VST3
fi
exec "$executable" "$@"
