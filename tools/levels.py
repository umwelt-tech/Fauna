"""Calibrate neutral trims from voicetest --measure, one row per key and patch."""
import math
from statistics import median
import sys

rows = {}
for line in open(sys.argv[1], encoding="utf-8"):
    if line[0].isdigit():
        i, key, rms, peak, name = line.strip().split(maxsplit=4)
        rows.setdefault((int(i), name), {})[int(key)] = (float(rms), float(peak))
assert len(rows) == 80
for j, ((index, name), notes) in enumerate(rows.items()):
    assert index == j + 1 and len(notes) == 9
    # Preserve the attack of struck tones. Use the typical two-second RMS
    # across registers, but constrain the loudest note in either channel.
    typical = median(rms for rms, _ in notes.values())
    maximum = max(peak for _, peak in notes.values())
    ratio = min(.047 / typical, .40 / maximum)
    level = min(8., -7. + 20. * math.log10(ratio))
    print(f'{level:.1f}f, // {index} {name}')
