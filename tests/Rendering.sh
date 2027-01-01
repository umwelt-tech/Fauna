#!/usr/bin/env bash
# Run after building the standalone. Xvfb + Mesa exercise JUCE's GLX path
# without touching the desktop GPU, audio devices or real preferences.
set -euo pipefail
cd "$(dirname "$0")/.."
exec bash tools/silent-test.sh xvfb-run -a -s '-screen 0 1442x928x24 +extension GLX' bash -seu <<'TEST'
export HOME="$XDG_RUNTIME_DIR/home"
export XDG_CONFIG_HOME="$HOME/.config"
unset FAUNA_RENDERER I3SOCK SWAYSOCK
mkdir -p "$XDG_CONFIG_HOME"
printf '# i3 config file (v4)\nfont pango:monospace 10\ndefault_border pixel 0\n' > "$HOME/i3.conf"
i3 -c "$HOME/i3.conf" &
wm=$!
trap 'kill "$wm" 2>/dev/null || true' EXIT
timeout 5 bash -c 'until i3-msg -t get_version >/dev/null 2>&1; do sleep .05; done'
python3 - 2>"$HOME/fauna.log" <<'PY' || { cat "$HOME/fauna.log" >&2; exit 1; }
import os
import subprocess
import time
from contextlib import contextmanager
from PIL import ImageGrab


def click(x, y):
    # i3 gives JUCE a 1440 x 900 editor below its title bar.
    subprocess.run(["xdotool", "mousemove", str(x + 1), str(y + 27), "click", "1"], check=True)


def wait_for(window, gl, settings=True):
    # Check both the native GL child and actual displayed pixels. A selected
    # renderer preference alone does not tell us whether the window painted.
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        tree = subprocess.check_output(["xwininfo", "-id", window, "-tree"], text=True)
        attached = "1440x900+1+27" in tree
        frame = ImageGrab.grab(xdisplay=os.environ["DISPLAY"])
        r, g, b = frame.getpixel((493 if settings else 221, 57))
        selected = r < 160 and g > 200 and b > 180
        keyboard = all(min(frame.getpixel((x, 875))) > 175 for x in (44, 1397))
        if attached == gl and selected and keyboard:
            return
        time.sleep(.15)
    raise RuntimeError(f"Expected gl={gl} settings={settings}, got {attached=} {selected=} {keyboard=}")


@contextmanager
def launch(gl, override=None):
    env = os.environ.copy()
    if override:
        env["FAUNA_RENDERER"] = override
    app = subprocess.Popen(["./run.sh"], env=env)
    try:
        window = subprocess.check_output(
            ["xdotool", "search", "--sync", "--onlyvisible", "--name", "^Fauna$"],
            text=True, timeout=10).strip()
        wait_for(window, gl, settings=False)
        click(514, 40)
        wait_for(window, gl)
        yield window
        subprocess.run(["i3-msg", "-q", f'[id="{window}"] kill'], check=True)
        if app.wait(timeout=5) != 0:
            raise RuntimeError("Fauna failed to close cleanly")
    finally:
        if app.poll() is None:
            app.kill()
            app.wait()


# A fresh install uses GL. The user can still choose software, and a
# one-off environment override must leave that saved choice alone.
with launch(True) as window:
    click(204, 330)
    wait_for(window, False)
with launch(True, override="opengl"):
    pass

with launch(False) as window:
    click(530, 330)
    wait_for(window, True)
    click(235, 40)  # Leaving Settings immediately must keep OpenGL.
    wait_for(window, True, settings=False)

with launch(False, override="software"):
    pass
with launch(True) as window:
    click(204, 330)
    wait_for(window, False)
    click(1320, 130)  # Restore defaults.
    wait_for(window, True)

print("Passed OpenGL startup, live switching, renderer recall, overrides and reset")
PY
TEST
