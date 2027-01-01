#!/usr/bin/env bash
# Run Fauna tests without access to the desktop audio server or
# sound devices. This wrapper never reconfigures, pauses or mutes the desktop.
set -euo pipefail
umask 077
if (( $# == 0 )); then
    printf 'Usage: bash tools/silent-test.sh command [arguments...]\n' >&2
    exit 2
fi
uid="$(id -u)"
if [[ "$1" != --isolated-audio-child ]]; then
    for binary in bwrap pulseaudio pactl; do
        command -v "$binary" >/dev/null || { echo "Silent tests require $binary" >&2; exit 2; }
    done
    # A failed namespace setup must never fall through to executing the test.
    exec bwrap --die-with-parent --bind / / --unshare-pid --proc /proc \
        --unshare-ipc --dev /dev --tmpfs /dev/shm --tmpfs "/run/user/$uid" \
        --unshare-net -- /bin/bash --noprofile --norc "$0" --isolated-audio-child "$@"
fi
shift
[[ ! -e /dev/snd && ! -e /dev/dsp && ! -S "/run/user/$uid/pulse/native" && ! -S "/run/user/$uid/pipewire-0" ]] \
    || { echo 'Audio devices or desktop sockets still visible. Test stopped.' >&2; exit 3; }
unset DISPLAY WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS DBUS_STARTER_ADDRESS
unset JACK_SERVER PIPEWIRE_CORE PIPEWIRE_REMOTE PULSE_SOURCE PULSE_SINK PULSE_SERVER PULSE_CLIENTCONFIG
runtime="$(mktemp -d "/run/user/$uid/fauna-XXXXXXXX")"
export XDG_RUNTIME_DIR="$runtime" PIPEWIRE_RUNTIME_DIR="$runtime" JACK_NO_START_SERVER=1
export PULSE_RUNTIME_PATH="$runtime/pulse" PULSE_STATE_PATH="$runtime/state"
export PULSE_COOKIE="$runtime/cookie" PULSE_CLIENTCONFIG="$runtime/client.conf"
# Inside the private device namespace, Xvfb cannot use the desktop GPU.
# Prefer software rendering where GLVND can otherwise load an absent device.
export LIBGL_ALWAYS_SOFTWARE=1
if [[ -r /usr/share/glvnd/egl_vendor.d/50_mesa.json ]]; then
    export __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json
fi
export ALSA_CONFIG_PATH="$runtime/alsa.conf"
export PULSE_SERVER="unix:$runtime/pulse/native" PULSE_SINK=silent_tests PULSE_SOURCE=silent_tests.monitor
mkdir -m 700 "$PULSE_RUNTIME_PATH" "$PULSE_STATE_PATH"
printf 'autospawn = no\nenable-shm = no\ncookie-file = %s\n' "$PULSE_COOKIE" >"$PULSE_CLIENTCONFIG"
printf 'pcm.!default { type null }\n' >"$ALSA_CONFIG_PATH"
pulseaudio --daemonize=no --exit-idle-time=-1 --disable-shm=yes --use-pid-file=no \
    --log-target=stderr -n \
    --load="module-native-protocol-unix socket=$runtime/pulse/native auth-cookie=$PULSE_COOKIE" \
    --load="module-null-sink sink_name=silent_tests rate=48000 channels=2" \
    >"$runtime/server.log" 2>&1 &
pid=$!
cleanup(){
    kill "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
    # The namespace owns the throwaway runtime and removes it at exit.
}
trap cleanup EXIT
for _ in {1..100}; do
    if ! kill -0 "$pid" 2>/dev/null; then break; fi
    if [[ -S "$runtime/pulse/native" ]] && [[ "$(pactl -s "$PULSE_SERVER" get-default-sink 2>/dev/null || :)" == silent_tests ]]; then break; fi
    sleep .03
done
if [[ "$(pactl -s "$PULSE_SERVER" list short sinks | cut -f2,3)" != $'silent_tests\tmodule-null-sink.c' ]] ||
   [[ "$(pactl -s "$PULSE_SERVER" list short sources | cut -f2)" != silent_tests.monitor ]]; then
    echo 'Could not verify the private null device. Test stopped.' >&2
    tail -8 "$runtime/server.log" >&2
    exit 4
fi
printf 'Audio isolated. One null sink, no physical sound devices or desktop audio sockets.\n'
"$@"
