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


def wait_for(window, gl, settings=True, timeout=8):
    # Check both the native GL child and actual displayed pixels. A selected
    # renderer preference alone does not tell us whether the window painted.
    deadline = time.monotonic() + timeout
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
def launch(gl):
    app = subprocess.Popen(["./run.sh"])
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


with launch(False) as window:
    start = time.monotonic()
    click(530, 330)  # Try OpenGL and let the confirmation expire.
    wait_for(window, True)
    wait_for(window, False, timeout=17)
    if time.monotonic() - start < 10:
        raise RuntimeError("OpenGL did not stay active for the trial")
    click(530, 330)
    wait_for(window, True)
    click(615, 400)  # Keep OpenGL.
    wait_for(window, True)

with launch(True) as window:
    click(204, 330)  # Return to software.
    wait_for(window, False)

with launch(False):
    pass
print("Passed live OpenGL preview, automatic rollback and renderer recall")
PY
TEST
