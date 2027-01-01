#!/usr/bin/env bash
# Linux display regression. Run from the checkout after building the standalone.
# Exercise the real launcher with i3 assigning a wide tile and no GLX available.
set -euo pipefail
cd "$(dirname "$0")/.."
exec bash tools/silent-test.sh xvfb-run -a -s '-screen 0 3840x2114x24 -extension GLX' bash -seu <<'TEST'
export HOME="$XDG_RUNTIME_DIR/home"
export XDG_CONFIG_HOME="$HOME/.config"
unset FAUNA_RENDERER I3SOCK SWAYSOCK
mkdir -p "$XDG_CONFIG_HOME"
printf '# i3 config file (v4)\nfont pango:monospace 10\ndefault_border pixel 0\n' > "$HOME/i3.conf"
i3 -c "$HOME/i3.conf" &
wm=$!
trap 'kill "$wm" 2>/dev/null || true' EXIT
timeout 5 bash -c 'until i3-msg -t get_version >/dev/null 2>&1; do sleep .05; done'
./run.sh >"$HOME/fauna.log" 2>&1 &
app=$!
trap 'kill "$app" "$wm" 2>/dev/null || true' EXIT
python3 - "$app" <<'PY'
import os
import subprocess
import sys
import time
from PIL import ImageGrab


def wait_for_page(tab_x, keyboard):
    # Check the selected tab and both ends of the keyboard in the displayed
    # pixels. A mapped window and an offscreen component snapshot can both
    # succeed when the actual editor is blank or clipped.
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        os.kill(int(sys.argv[1]), 0)
        frame = ImageGrab.grab(xdisplay=os.environ["DISPLAY"])
        r, g, b = frame.getpixel((tab_x, 92))
        keys = [min(frame.getpixel((x, 2030))) > 175 for x in (350, 3490)]
        if r < 160 and g > 200 and b > 180 and all(k == keyboard for k in keys):
            return
        time.sleep(.1)
    raise RuntimeError(f"Editor not drawn correctly (tab at {tab_x}, keyboard {keys})")


wait_for_page(740, True)
subprocess.run(["xdotool", "mousemove", "1090", "118", "click", "1"], check=True)
wait_for_page(1010, False)
subprocess.run(["xdotool", "mousemove", "1430", "118", "click", "1"], check=True)
wait_for_page(1395, True)
# A click on the unavailable OpenGL choice must leave the editor usable.
subprocess.run(["xdotool", "mousemove", "1475", "792", "click", "1",
                "mousemove", "800", "118", "click", "1"], check=True)
wait_for_page(740, True)
print("Passed tiled startup, browser and graphics settings without GLX")
PY
TEST
