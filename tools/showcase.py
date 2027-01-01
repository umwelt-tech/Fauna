"""Offline listening examples rendered in Fauna's VST3. No audio device required."""
import json
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
import pedalboard

from vst3_state import select, write

bundle, dest = map(Path, sys.argv[1:3])
dest.mkdir(exist_ok=True, parents=True)
plugin = pedalboard.load_plugin(str(bundle))
programs = plugin.parameters['program'].valid_values
rate = 48000
tracks = []
cues = []


def match_level(x):
    """Apply a single gain to the whole take, keeping both channels together."""
    peak = abs(x).max()
    assert .001 < peak < .941 and np.isfinite(x).all()
    # Ignore quiet spaces between calls when comparing a sequence of short
    # chirps with a long howl. Preserve the singer's own dynamic range.
    blocks = x.reshape(-1, rate // 10)
    energy = np.mean(blocks * blocks, axis=1)
    rms = np.sqrt(np.mean(energy[energy > .03 * energy.mean()]))
    x *= min(.81 / peak, .077 / rms)
    x[..., -5760:] *= np.linspace(1, 0, 5760)


def export(path, title, audio):
    # Each row is one interleaved frame. No effects or audio playback.
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(rate),
                    '-ac', str(audio.shape[1]), '-i', '-', '-c:a', 'flac', '-sample_fmt', 's32',
                    '-metadata', 'artist=Umwelt Technologies', '-metadata',
                    f'title=Fauna 3.1 / {title}', str(dest / path)],
                   input=audio.astype('<f4').tobytes(), check=True)


def perform(index, duration, notes):
    """Render a list of (MIDI key, onset in seconds, held time, velocity)."""
    program = programs[index - 1]
    plugin.program = program
    plugin.raw_state = plugin.raw_state
    events = []
    for key, time, sustain, velocity in notes:
        assert 0 <= time < time + sustain < duration
        events.extend([(bytes([144, key, velocity]), time),
                       (bytes([128, key, 0]), time + sustain)])
    x = plugin(sorted(events, key=lambda event: event[1]), duration=duration,
               sample_rate=rate, buffer_size=256)
    assert x.shape == (2, rate * duration)
    match_level(x)
    start = sum(track.shape[1] for track in tracks) // rate
    cues.append(f'{start // 60}:{start % 60:02}   {index:03}   {program}')
    tracks.append(x)


# A thrush opens the piece with a rising minor third and a fifth. The
# wolf takes the tune down an octave. Let the last howl rise and fall
# before the human voice answers.
perform(1, 9, [
    (62, .08, 1.57, 85), (65, 1.64, .34, 76), (69, 1.97, 2.16, 92),
    (72, 4.44, .24, 75), (69, 4.7, .45, 91), (67, 5.16, .28, 76),
    (65, 5.47, .69, 87), (64, 6.18, .19, 73), (62, 6.4, 2.03, 81)])
perform(9, 8, [
    (50, .05, 1.62, 86), (53, 1.64, .78, 75), (57, 2.4, 4.67, 98)])
perform(13, 7, [
    (57, .06, 1.41, 85), (60, 1.43, .52, 79), (62, 1.93, 2.12, 97),
    (60, 4.41, .51, 82), (57, 4.9, 1.59, 73)])

# Recirculating baleen folds, a dolphin whistle, then the much shorter
# pulses of a porpoise. The last two animals share a rising D–A call.
perform(17, 9, [
    (45, .08, 4.25, 91), (41, 4.31, 1.31, 75), (38, 5.57, 2.46, 82)])
perform(19, 7, [
    (62, .06, .61, 89), (69, .69, 1.58, 91), (72, 2.62, .29, 79),
    (74, 2.89, 1.13, 98), (72, 4.09, .42, 81), (69, 4.48, 2.1, 84)])
perform(20, 4, [
    (62, .04, .47, 88), (69, .64, .73, 96), (62, 1.75, .36, 73),
    (69, 2.29, 1.42, 84)])

# Scraper, buckling plate, moving wing. Keep each mechanism exposed long
# enough to hear a few strokes before introducing another pitch.
perform(21, 7, [
    (74, .07, 2.08, 94), (77, 2.43, .48, 79), (74, 3.03, .65, 86),
    (69, 3.97, 1.11, 76), (74, 5.17, 1.47, 92)])
perform(23, 6, [
    (62, .06, 3.03, 88), (65, 3.34, .64, 75), (69, 4.13, 1.37, 95)])
perform(24, 6, [
    (50, .05, 5.23, 79), (57, 1.73, 1.69, 74), (53, 3.51, 1.57, 67)])

# Four imaginary species. The wing file gives the thrush's figure a new
# articulation. Hold open intervals for the two large resonant bodies.
perform(25, 6, [
    (62, .04, .59, 79), (65, .7, .33, 85), (69, 1.04, 1.71, 92),
    (65, 3.02, .42, 84), (64, 3.47, .26, 77), (62, 3.79, 1.63, 93)])
perform(31, 8, [
    (41, .06, 3.38, 81), (48, 1.12, 2.45, 73),
    (43, 3.94, 2.8, 78), (50, 4.39, 2.55, 88)])
perform(40, 6, [
    (57, .06, .71, 89), (60, .81, .32, 76), (62, 1.14, 1.54, 94),
    (65, 2.97, .62, 84), (64, 3.58, .28, 77), (62, 3.9, 1.56, 85)])
perform(48, 9, [
    (50, .06, 3.74, 83), (53, 1.61, 2.16, 66), (57, 2.31, 1.54, 76),
    (48, 4.06, 1.58, 71), (55, 4.14, 1.53, 67),
    (50, 5.81, 2.01, 79), (57, 6.05, 1.65, 68), (62, 6.41, 1.32, 63)])

out = np.concatenate(tracks, axis=1)
export('Instruments.flac', 'Wildlife and Chimeras', out.T)
print(out.shape[1] / rate, 'seconds', float(abs(out).max()))

# A separate set of miniature performances for the new bank. Keep the
# longer tones intact so that the changing timbre is audible.
tracks.clear()
cues.append('\nOddities.flac   /   Fauna 3.1')
perform(49, 5, [
    (81, .04, .64, 91), (77, .22, .58, 84), (74, .42, .65, 80), (69, .65, 1.26, 82),
    (72, 1.37, .58, 75), (76, 1.74, .58, 81), (77, 2.11, .41, 85),
    (74, 2.56, 1.67, 89), (81, 2.64, 1.53, 78)])
perform(53, 5, [(62, .06, 2.71, 92), (69, 2.92, .52, 86), (65, 3.54, 1.1, 96)])
perform(57, 6, [
    (38, .03, .72, 106), (50, 1.01, .33, 93), (45, 1.45, .39, 82),
    (38, 2.14, .98, 91), (41, 3.32, .41, 87), (43, 3.96, .46, 99), (38, 4.64, .86, 102)])
perform(61, 7, [(53, .05, 5.52, 77), (60, .48, 4.96, 72), (69, .95, 2.65, 69),
                (67, 3.64, 1.91, 76)])
perform(65, 7, [(38, .05, 5.79, 94), (45, 1.42, 4.45, 82)])
perform(66, 6, [(key, .07 + i * .35, .8 if i < 11 else 1.37, 87 - i % 4 * 4)
                for i, key in enumerate((50, 57, 62, 65, 69, 72, 74, 69, 67, 64, 60, 62))])
perform(70, 4, [(57, .04, .33, 91), (69, .48, .22, 81), (69, .79, .29, 86),
                (53, 1.36, .36, 98), (72, 1.83, .23, 84), (69, 2.14, .24, 86), (62, 2.65, .91, 97)])
perform(75, 6, [(64, .1, 4.79, 82), (69, 1.72, 2.73, 72)])
perform(80, 9, [(38, .04, 6.82, 94), (45, .62, 6.14, 74), (53, 1.18, 5.53, 68),
                (62, 3.25, 3.43, 71)])
oddities = np.concatenate(tracks, axis=1)
export('Oddities.flac', 'Oddities', oddities.T)
print('Oddities', oddities.shape[1] / rate, 'seconds', float(abs(oddities).max()))

# Keep the score comparison separate. Give four different profiles the
# identical single larynx and mouth from 013, then apply the same text.
if len(sys.argv) == 4:
    voices = Path(sys.argv[3])
    names = plugin.parameters['voice'].valid_values
    word_clips = []
    cues.append('\nWords.flac   /   Follow the moon   /   013 Open Throat, A3, solo')
    with TemporaryDirectory() as folder:
        path = Path(folder) / 'voice.raw'
        for j, profile in enumerate((40, 0, 22, 5)):
            subprocess.run([str(voices), '13', 'Follow the moon', str(path), str(profile)], check=True)
            x = np.fromfile(path, dtype=np.float32)
            assert x.size == 5 * rate
            match_level(x)
            word_clips.append(x)
            cues.append(f'0:{j * 5:02}   {names[profile]}')
    export('Words.flac', 'Follow the moon', np.concatenate(word_clips)[:, None])

# A single D4, the same pitch and velocity at each step. The first
# three takes have no active commands. Only the last one runs the score.
cricket = select(plugin, programs[20])
lips = dict(cricket, sourceb=4, pitchb=-12, mixb=.58, pulseb=.16, tensionb=.68,
            stage2=2, inputs2=4 | 2, outlets=8)
mouth = dict(lips, stage3=6, inputs3=8, outlets=16, lyrics='Follow the moon')
takes = []
cues.append('\nReef Cricket.flac   /   One D4 per step')
for patch, caption in [(cricket, '021 Meadow Cricket'),
                       (lips, 'Add phonic lips and an air sac'),
                       (mouth, 'Connect a mouth, words detached'),
                       (dict(mouth, attached=True), 'Attach “Follow the moon”')]:
    state = write(plugin, patch)
    assert state['attached'] == patch['attached'] and state['lyrics'] == patch['lyrics']
    events = [(bytes([144, 62, 94]), .06), (bytes([128, 62, 0]), 3.18)]
    x = plugin(events, duration=4, sample_rate=rate, buffer_size=256)
    assert np.max(abs(x)) > .001 and np.isfinite(x).all()
    assert all(np.max(abs(x - old)) > .001 for old in takes)
    if patch is mouth:
        (dest / 'Reef Cricket.fauna').write_text(json.dumps(state, indent=2) + '\n', encoding='utf-8')
    cues.append(f'0:{4 * len(takes):02}   {caption}')
    takes.append(x)
comparison = np.concatenate(takes, axis=1)
match_level(comparison)
export('Reef Cricket.flac', 'Building a Reef Cricket', comparison.T)

cues.append('\nCutaway.mp4   /   Anatomy in motion')
for j, number in enumerate((1, 21, 23, 24, 17, 19, 31, 13)):
    score = '   /   Follow the moon' if number == 13 else ''
    cues.append(f'0:{j * 4:02}   {number:03}   {programs[number-1]}{score}')

(dest / 'Tracklist.txt').write_text('\n'.join(cues) + '\n', encoding='utf-8')
