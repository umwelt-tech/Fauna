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
from PIL import ImageGrab, ImageChops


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
        r, g, b = frame.getpixel((493 if settings else 221, 84))
        selected = r > 140 and g < 104 and b < 80
        keyboard = all(min(frame.getpixel((x, 875))) > 155 for x in (44, 1397))
        keyboard &= max(frame.getpixel((65, 834))) < 110
        if attached == gl and selected and keyboard:
            return
        time.sleep(.15)
    raise RuntimeError(f"Expected gl={gl} settings={settings}, got {attached=} {selected=} {keyboard=}")


def check_animation(window, gl):
    click(235, 40)
    wait_for(window, gl, settings=False)
    click(1230, 39)  # Audition, isolated null sink
    subprocess.run(["xdotool", "mousemove", "1100", "10"], check=True)
    # Exclude handles, readouts and the motor score. Two changes inside
    # the airway rule out a one-off page paint or a static held key.
    deadline = time.monotonic() + 8
    previous, changes = None, 0
    while time.monotonic() < deadline:
        frame = ImageGrab.grab(xdisplay=os.environ["DISPLAY"]).crop((570, 253, 1210, 400))
        if previous is not None:
            delta = ImageChops.difference(previous, frame).convert("L")
            if sum(delta.histogram()[18:]) > 600:
                changes += 1
        previous = frame
        if changes >= 2:
            break
        time.sleep(.15)
    click(1320, 40)
    if changes < 2:
        raise RuntimeError(f"Static cutaway during audition with {gl=}")
    click(514, 40)
    wait_for(window, gl)


@contextmanager
def launch(gl, override=None):
    env = os.environ.copy()
    if override:
        env["FAUNA_RENDERER"] = override
    app = subprocess.Popen([env.get("FAUNA_TEST_STANDALONE", "./run.sh")], env=env)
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
    check_animation(window, True)
    click(204, 330)
    wait_for(window, False)
    check_animation(window, False)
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
    check_animation(window, True)
    click(204, 330)
    wait_for(window, False)
    check_animation(window, False)
    click(1320, 130)  # Restore defaults.
    wait_for(window, True)

print("Passed OpenGL startup, animated cutaways, live switching, renderer recall, overrides and reset")
PY
TEST
