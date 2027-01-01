"""Optional VST3 integration and bank export. Needs pedalboard and numpy."""
import argparse
import json
import sys
from pathlib import Path

import numpy as np
import pedalboard


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from vst3_state import read, select, write


def note(plugin, key=60, velocity=102, duration=.55, release=.42):
    events = [(bytes([144, key, velocity]), .01)]
    if release is not None:
        events.append((bytes([128, key, 0]), release))
    audio = plugin(events, duration=duration, sample_rate=48000, buffer_size=137)
    assert audio.shape == (2, round(48000 * duration))
    assert np.isfinite(audio).all() and np.max(abs(audio)) < .941
    assert np.max(abs(audio[:, :474])) < 1e-5, 'early sound'
    return audio


def check_singers(plugin, programs):
    """Check the pitch and changing harmonic balance of sustained natural calls."""
    def rms(x):
        return np.sqrt(np.mean(x*x))

    for index in (0, 8, 12):  # Thrush, wolf, human
        select(plugin, programs[index])
        for key in (48, 60, 72):
            context = (programs[index], key)
            soft = note(plugin, key, 48, 1., None).mean(axis=0)
            hard = note(plugin, key, 118, 3., None).mean(axis=0)
            assert rms(hard[:48000]) > 1.6*rms(soft), ('velocity', context)
            tail = hard[-48000:].reshape(10, 4800)
            assert rms(tail) > .002, ('lost sustain', context)
            expected = 440*2**((key-69)/12)
            # Normalise each frame, so simple level modulation cannot
            # substitute for a changing mix of harmonics on the held note.
            spectrum = abs(np.fft.rfft(tail*np.hanning(4800)))**2
            f = np.fft.rfftfreq(4800, 1/48000)
            bands = np.stack([spectrum[:, abs(f-h*expected) < .42*expected].sum(axis=1)
                              for h in range(1, 9)], axis=1)
            assert np.min(bands.sum(axis=1)) > 0, ('lost pitch', context)
            timbre = np.sqrt(bands / bands.sum(axis=1, keepdims=True))
            assert np.ptp(timbre, axis=0).max() > .035, ('static timbre', context)
            # Give the portamento time to settle. The howling wolf can
            # bend more widely around the played note than the other profiles.
            part = hard[24000:]
            power = abs(np.fft.rfft(part*np.hanning(len(part)), n=262144))
            bins = np.fft.rfftfreq(262144, 1/48000)
            region = abs(bins-expected) < expected*.09
            pitch = bins[region][np.argmax(power[region])]
            assert power[region].max() > .05*power.max(), ('weak fundamental', context)
            limit = 45 if index == 8 else 25
            assert abs(1200*np.log2(pitch/expected)) < limit, (context, pitch)
    print('Passed velocity, pitch and held-note motion at C3, C4 and C5 for thrush, wolf and human')


def check_graph(plugin, programs):
    select(plugin, programs[24])
    plugin.voice = 'Human'
    plugin.tongue = .87
    plugin.decay_s = .61
    plugin.teeth = .72
    plugin.beak = .84
    plugin.air_sac = .58
    plugin.membrane = .93
    # Hybridise two unrelated drives and bring their parallel branches
    # together in a shared air sac. Tap both the wing and the final mouth.
    plugin.organ_a = 'File & scraper'
    plugin.organ_b = 'Phonic lips'
    plugin.detune_b_st = 7.1
    plugin.strength_b = .41
    plugin.body_i, plugin.in_i = 'Wing plate', 1
    plugin.body_ii, plugin.in_ii = 'Melon', 2
    plugin.body_iii, plugin.in_iii = 'Air sac', 4 | 8
    plugin.body_iv, plugin.in_iv = 'Mouth', 16
    plugin.output_taps = 4 | 32
    block = plugin.raw_state
    expect = read(plugin)
    for name, value in {'species': 40, 'tongue': .87, 'decay': .61, 'teeth': .72,
                        'beak': .84, 'sac': .58, 'membrane': .93, 'sourcea': 5,
                        'sourceb': 4, 'pitchb': 7.1, 'mixb': .41, 'stage1': 4,
                        'inputs1': 1, 'stage2': 5, 'inputs2': 2, 'stage3': 2,
                        'inputs3': 12, 'stage4': 6, 'inputs4': 16, 'outlets': 36}.items():
        assert abs(expect[name]-value) < .001, name
    mixed = note(plugin)
    assert np.max(abs(mixed)) > .001
    plugin.output_taps = 4
    assert np.max(abs(mixed-note(plugin))) > .001, 'output tap ignored'
    plugin.in_i = 0
    assert np.max(abs(note(plugin))) < 1e-7, 'disconnected branch leaked'
    select(plugin, programs[0])
    plugin.raw_state = block
    assert read(plugin) == expect and np.array_equal(mixed, note(plugin)), 'lost graph on recall'
    plugin.output_taps = 0
    assert np.max(abs(note(plugin))) < 1e-7, 'disconnected output leaked'
    print('Passed custom hybrid, routing, disconnection and exact VST3 host recall')


def check_score(plugin, programs):
    # Simulate a project saved with an optional text score. Use compact
    # JSON in the existing VST3 component so all chunk offsets stay valid.
    patch = select(plugin, programs[12])
    natural = note(plugin, 57, 103, 1.8, 1.25)
    for words in ('Follow the moon', '/ m uw n'):
        for attached in (False, True):
            state = dict(patch, lyrics=words, attached=attached)
            assert write(plugin, state) == state
            take = note(plugin, 57, 103, 1.8, 1.25)
            if attached:
                assert np.max(abs(take-natural)) > .001, 'attached score ignored'
            else:
                assert np.array_equal(take, natural), 'detached score changed the natural call'
            block = plugin.raw_state
            select(plugin, programs[0])
            plugin.raw_state = block
            assert read(plugin) == state, 'lost words or attachment state'
    print('Passed optional English and phonetic scores, detached audio identity and host recall')


def test(bundle, export):
    bundle = bundle.resolve()
    try:
        plugin = pedalboard.load_plugin(str(bundle))
    except ImportError:
        # Some Windows hosts accept only the PE module inside the bundle.
        if sys.platform != 'win32' or not bundle.is_dir():
            raise
        module = bundle / 'Contents' / 'x86_64-win' / 'Fauna.vst3'
        print('Retrying with the Windows module', module, flush=True)
        plugin = pedalboard.load_plugin(str(module))
    programs = plugin.parameters['program'].valid_values
    names = plugin.parameters['voice'].valid_values
    assert len(names) == 41 and names[-1] == 'Human'
    assert len(programs) == len(set(programs)) == 80
    assert not {'delivery', 'vowel', 'imprint', 'partner', 'duet', 'width', 'borrow'}.intersection(plugin.parameters)
    assert {'decay_s', 'sustain', 'attack_s', 'release_s'}.issubset(plugin.parameters)
    assert {'teeth', 'beak', 'air_sac', 'membrane'}.issubset(plugin.parameters)
    assert programs[0] == 'Wildlife / Dawn Thrush'
    assert programs[48].startswith('Oddities / ')
    assert programs[24] == 'Chimeras / Amberwing'
    profiles, drivers, chambers = set(), set(), set()
    if export:
        export.mkdir(parents=True, exist_ok=True)
    for i, program in enumerate(programs):
        p = select(plugin, program)
        assert program.startswith('Wildlife / ' if i < 24 else 'Chimeras / ' if i < 48 else 'Oddities / '), program
        assert not {'duet', 'width', 'blend', 'partner'}.intersection(p)
        assert p['format'] == 'umwelt.fauna.3' and p['program'] == i, program
        assert p['lyrics'] == '' and p['attached'] is False, program
        profiles.add(p['species'])
        drivers.update((p['sourcea'], p['sourceb']))
        # Every active part of a factory animal has a path to an outlet.
        required = int(p['outlets'])
        for stage in range(4, 0, -1):
            kind = p[f'stage{stage}']
            chambers.add(kind)
            inputs = int(p[f'inputs{stage}'])
            bit = 1 << (stage+1)
            assert bool(required & bit) == bool(kind) == bool(inputs), program
            assert 0 <= inputs < bit, program
            required = (required & ~bit) | inputs
        assert p['sourcea'] and required == (3 if p['sourceb'] else 1), program
        assert np.max(abs(note(plugin))) > .00001, program
        assert read(plugin) == p, program
        if export:
            name = f"{i+1:03d} " + program.replace(' / ', ' - ')
            (export / (name + '.fauna')).write_text(json.dumps(p, indent=2) + '\n', encoding='utf-8')
        if (i+1) % 12 == 0:
            print('Passed through', i+1, program, flush=True)
    assert profiles == set(range(41))
    assert drivers == chambers == set(range(8))
    check_singers(plugin, programs)
    check_graph(plugin, programs)
    check_score(plugin, programs)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('plugin', type=Path)
    parser.add_argument('--export', type=Path)
    args = parser.parse_args()
    test(args.plugin, args.export)
