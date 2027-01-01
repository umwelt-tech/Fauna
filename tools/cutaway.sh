#!/usr/bin/env bash
# Offline performance for the playing guide. Run from the checkout. The raw
# frames take about 2.9 GiB in the build tree until the encoder finishes.
set -euo pipefail
cd "$(dirname "$0")/.."
folder="$(mktemp -d build-release/capture-XXXXXX)"
trap 'rm -rf "$folder"' EXIT
destination="${1:-build-release/Cutaway.mp4}"
export FAUNA_RENDERER=software
bash tools/silent-test.sh xvfb-run -a -s '-screen 0 1920x1200x24 +extension GLX' \
    build-release/inspect_voice --performance "$folder"
bash tools/silent-test.sh ffmpeg -loglevel error -y \
    -f rawvideo -pix_fmt rgb24 -s 1440x900 -r 25 -i "$folder/frames.rgb" \
    -f f32le -ar 48000 -ac 2 -i "$folder/audio.f32" \
    -c:v libx264 -threads 2 -preset fast -crf 16 -pix_fmt yuv420p \
    -c:a aac -b:a 256k -af volume=1.65 -movflags +faststart \
    -metadata artist="Umwelt Technologies" -metadata title="Fauna 3.1 / Anatomy in motion" \
    "$destination"
