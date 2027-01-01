"""Longer offline VST3 checks. Run under the isolated audio wrapper."""
from pathlib import Path
import sys

import numpy as np
import pedalboard

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from vst3_state import select, write


def check(audio, case):
    assert audio.shape[0] == 2 and np.isfinite(audio).all(), case
    peak = float(abs(audio).max())
    assert .00001 < peak < .941, (case, peak)
    return peak


def stress(bundle):
    plugin = pedalboard.load_plugin(str(bundle))
    programs = plugin.parameters['program'].valid_values
    assert len(programs) == 80
    levels = []
    # Cover every program at phone, CD, studio and high rates with
    # overlapping notes and pedal, including non-power-of-two host blocks.
    for rate, block in [(32000, 31), (44100, 256), (48000, 511), (96000, 1024), (192000, 137)]:
        for number, name in enumerate(programs):
            patch = select(plugin, name)
            key = (36, 47, 59, 72, 80)[number % 5]
            events = [(bytes([176, 64, 127]), 0.), (bytes([144, key, 71]), .013),
                      (bytes([144, key+7, 116]), .116), (bytes([128, key, 0]), .23),
                      (bytes([128, key+7, 0]), .35), (bytes([176, 64, 0]), .46)]
            data = plugin(events, duration=.64, sample_rate=rate, buffer_size=block)
            levels.append(check(data, (rate, name)))
            assert not data[:, :int(.013*rate)-2].any(), (rate, name, 'early onset')
            assert not patch['attached'] and not patch['lyrics']
        print('80 programs at', rate, 'Hz, block', block, 'passed', flush=True)

    # Exceed the 16 slots and hold through the pedal. Check tail drain and
    # the MIDI all-sound-off path independently of the host reset.
    for i in [0, 8, 20, 23, 30, 48, 52, 56, 60, 63, 64, 79]:
        state = select(plugin, programs[i])
        if i in (0, 8, 60, 63):
            write(plugin, dict(state, attached=True, lyrics='/ w iy _ t r ae k s'))
        notes = [(bytes([176, 64, 127]), 0.)]
        for j in range(30):
            key = 38 + j
            notes.extend([(bytes([144, key, 80+j]), .01*j), (bytes([128, key, 0]), .01*j+.009)])
        for cc in (64, 120):
            events = notes + [(bytes([176, cc, 0]), .38)]
            wave = plugin(events, duration=4., sample_rate=48000, buffer_size=193)
            check(wave, (i, cc))
            assert not wave[:, (20500 if cc == 120 else -12000):].any(), (i, cc, 'stuck notes')
        print('Voice stealing, panic and pedal release passed', i+1, flush=True)
    print('400 renders and 24 polyphony runs. Peak range', min(levels), max(levels))


if __name__ == '__main__':
    stress(sys.argv[1])
