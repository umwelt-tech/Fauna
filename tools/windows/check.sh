#!/usr/bin/env bash
# Run a Windows Release standalone and the actual VST3 from Linux with Wine.
set -euo pipefail
cd "$(dirname "$0")/../.."
products="${1:?Expected a Release folder with Standalone and VST3}"
sdk="${JUCE_PATH:-build-release/_deps/juce-src}/modules/juce_audio_processors_headless/format_types/VST3_SDK"
standalone="$products/Standalone/Fauna.exe"
module="$products/VST3/Fauna.vst3/Contents/x86_64-win/Fauna.vst3"
test -s "$standalone"
test -s "$module"
mkdir -p build-win-qa
work="$(mktemp -d "$PWD/build-win-qa/test-XXXXXX")"
trap 'rm -rf "$work"' EXIT
nice -n 8 "${MINGW_CXX:-x86_64-w64-mingw32-clang++}" \
    -static -std=c++20 -O2 -DNOMINMAX -DNDEBUG -Wno-pragma-pack -I "$sdk" \
    tools/windows/Host.cpp "$sdk/pluginterfaces/base/funknown.cpp" \
    "$sdk/pluginterfaces/base/coreiids.cpp" "$sdk/public.sdk/source/common/memorystream.cpp" \
    -lole32 -s -o "$work/host.exe"
bash tools/silent-test.sh xvfb-run -a -s '-screen 0 1920x1200x24 +extension GLX' \
    bash -seu -- "$work" "$standalone" "$module" "${2:-80}" <<'TEST'
export HOME="$1/home" XDG_CONFIG_HOME="$1/home/.config" WINEPREFIX="$1/windows"
export WINEARCH=win64 WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
export FAUNA_RENDERER=software WINE_D3D_CONFIG=renderer=gdi
mkdir -p "$XDG_CONFIG_HOME" "$WINEPREFIX"
unset I3SOCK SWAYSOCK
trap 'wineserver -k >/dev/null 2>&1 || true' EXIT
wineserver -p90
timeout 100 wineboot -i
timeout 45 wine "$2" --offline-check
echo 'Passed Windows standalone offline check'
timeout 180 wine "$1/host.exe" "$(winepath -w "$3")" presets "$4"
TEST
