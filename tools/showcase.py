"""Offline listening examples rendered in Fauna's VST3. No audio device required."""
import subprocess
import sys
from pathlib import Path

import numpy as np
import pedalboard

bundle, dest = map(Path, sys.argv[1:3])
dest.mkdir(exist_ok=True, parents=True)
plugin = pedalboard.load_plugin(str(bundle))
programs = plugin.parameters['program'].valid_values
rate = 48000
tracks = []
cues = []


def perform(index, duration, notes):
    plugin.program = programs[index-1]
    plugin.raw_state = plugin.raw_state
    events = []
    for key, time, sustain, velocity in notes:
        events.extend([(bytes([144, key, velocity]), time),
                       (bytes([128, key, 0]), time+sustain)])
    x = plugin(sorted(events, key=lambda event: event[1]), duration=duration,
               sample_rate=rate, buffer_size=256)
    assert .001 < abs(x).max() < .941 and np.isfinite(x).all()
    # Only level matching and a short end fade. The instruments are dry.
    x *= min(.81/abs(x).max(), .077/np.mean(x*x)**.5)
    x[:, -9600:] *= np.linspace(1, 0, 9600)
    start = sum(track.shape[1] for track in tracks) // rate
    cues.append(f'{start//60}:{start%60:02}   {index:03}   {programs[index-1]}')
    tracks.append(x)


# An opening piano miniature in D minor, with held bass notes.
perform(1, 9, [
    (38, .02, 2.23, 83), (57, .22, 1.95, 69), (62, .47, 1.60, 82),
    (65, .70, 1.34, 77), (69, .94, .89, 99), (72, 1.46, .61, 81),
    (46, 2.04, 1.9, 77), (53, 2.13, 1.61, 67), (62, 2.29, 1.64, 70),
    (69, 2.55, .37, 77), (67, 3.01, .48, 86), (65, 3.51, .44, 70),
    (43, 4.02, 1.4, 84), (53, 4.21, 1.15, 71), (58, 4.38, 1.03, 75),
    (64, 4.6, .88, 93), (62, 5.12, .4, 62), (45, 5.6, 1.01, 79),
    (55, 5.63, .92, 56), (61, 5.66, 1.01, 82), (64, 6.1, .54, 67),
    (38, 6.73, 1.66, 78), (57, 6.77, 1.64, 63), (62, 6.83, 1.61, 68),
    (65, 6.92, 1.45, 69), (69, 7.11, 1.16, 67)])
line = [(57, .03, .85, 89), (62, .94, .47, 97), (65, 1.45, 1.23, 86),
        (64, 2.7, .50, 72), (62, 3.26, 1.22, 80)]
pattern = [(key, .04 + .29*i, .61, 99 if i % 4 == 0 else 74 + 5*(i % 4))
           for i, key in enumerate([50, 57, 62, 65, 53, 60, 64, 69, 46, 53, 60, 62, 50, 57, 65, 62])]
chords = [(key, start+.01*n, 2.25, 79-n*6)
          for start, keys in [(.07, (50, 57, 65)), (2.7, (46, 53, 62))]
          for n, key in enumerate(keys)]
perform(5, 6, pattern)
perform(11, 5, line)
perform(13, 5, [(note+7, time, hold, velocity) for note, time, hold, velocity in line])
perform(21, 6, pattern)
perform(27, 5, line)
perform(29, 6, chords)
perform(34, 6, pattern)
perform(39, 5, line)
perform(42, 6, [(55, .07, 2.47, 97), (62, 2.75, 2.42, 86)])
perform(48, 6, [(57, .04, 2.11, 95), (62, 2.75, 2.24, 83)])
out = np.concatenate(tracks, axis=1)
subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(rate),
                '-ac', '2', '-i', '-', '-c:a', 'flac', '-sample_fmt', 's32',
                '-metadata', 'artist=Umwelt Technologies', '-metadata',
                'title=Fauna 2 / Animal instruments', str(dest/'Instruments.flac')],
               input=out.T.astype('<f4').tobytes(), check=True)
(dest/'Tracklist.txt').write_text('\n'.join(cues)+'\n', encoding='utf-8')
print(out.shape[1]/rate, 'seconds', float(abs(out).max()))

# The test driver exposes text compilation directly, including explicit
# phonetics. Keep the voice, keyboard and score comparison separate.
if len(sys.argv) == 4:
    from tempfile import TemporaryDirectory

    voices = Path(sys.argv[3])
    names = plugin.parameters['voice'].valid_values
    word_clips = []
    with TemporaryDirectory() as folder:
        path = Path(folder)/"voice.raw"
        for profile in (40, 0, 22, 5):
            subprocess.run([str(voices), '45', 'Follow the moon', str(path), str(profile)], check=True)
            x = np.fromfile(path, dtype=np.float32)
            assert x.size == 5*rate and .001 < abs(x).max() < .941 and np.isfinite(x).all()
            x *= min(.81/abs(x).max(), .077/np.mean(x*x)**.5)
            word_clips.append(x)
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(rate),
                    '-ac', '1', '-i', '-', '-c:a', 'flac', '-sample_fmt', 's32',
                    '-metadata', 'title=Fauna 2 / Follow the moon', str(dest/'Words.flac')],
                   input=np.concatenate(word_clips).astype('<f4').tobytes(), check=True)
    with (dest/'Tracklist.txt').open('a', encoding='utf-8') as listing:
        listing.write('\nWords.flac   /   Follow the moon   /   A3, solo, same settings\n')
        for j, profile in enumerate((40, 0, 22, 5)):
            listing.write(f'0:{j*5:02}   {names[profile]}\n')
