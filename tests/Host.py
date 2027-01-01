"""Optional VST3 integration and bank export. Needs pedalboard and numpy."""
import argparse
import json
from pathlib import Path
import numpy as np
import pedalboard


def read(plugin):
    data = plugin.preset_data
    return json.JSONDecoder().raw_decode(data[data.index(b'{'):].decode(errors='replace'))[0]


def select(plugin, program):
    plugin.program = program
    # Pedalboard 0.9.26 replays its cached parameter values on reset. Refresh
    # the external controller cache from the component after changing programs.
    plugin.raw_state = plugin.raw_state
    return read(plugin)


def check_piano(plugin):
    """Check attack, damping, MIDI dynamics and pitch in the shipped VST3."""
    def key_down(key, velocity):
        x = plugin([(bytes([144, key, velocity]), 0.0)], duration=2.1,
                   sample_rate=48000, buffer_size=251)
        assert np.isfinite(x).all() and abs(x).max() < .941
        return x.mean(axis=0)

    def rms(x):
        return np.sqrt(np.mean(x*x))

    for key in (48, 60, 72):
        soft, hard = (key_down(key, vel) for vel in (48, 118))
        start = rms(hard[:4800])
        assert start > 1.4*rms(soft[:4800]), 'lost velocity response'
        assert start > 3*rms(hard[-4800:]), 'lost struck-note decay'
        assert abs(hard).argmax() < 4800, 'late attack'
        # Find the strongest bin near the played fundamental. A narrow
        # search allows a bright second partial to dominate the attack.
        part = hard[4800:48000]
        power = abs(np.fft.rfft(part*np.hanning(len(part)), n=262144))
        bins = np.fft.rfftfreq(262144, 1/48000)
        expected = 440*2**((key-69)/12)
        region = abs(bins-expected) < expected*.05
        pitch = bins[region][np.argmax(power[region])]
        assert power[region].max() > .05*power.max()
        assert abs(1200*np.log2(pitch/expected)) < 5
    print('Passed VST3 piano attack, velocity, decay and pitch at C3, C4 and C5')


def test(bundle, export):
    plugin = pedalboard.load_plugin(str(bundle))
    programs = plugin.parameters['program'].valid_values
    names = plugin.parameters['voice'].valid_values
    assert len(names) == 41 and names[-1] == 'Human'
    assert len(programs) == len(set(programs)) == 48
    assert not {'delivery', 'vowel', 'imprint'}.intersection(plugin.parameters)
    assert {'decay_s','sustain','attack_s','release_s'}.issubset(plugin.parameters)
    assert programs[0] == 'Instruments / Thrush Piano'
    profiles = set()
    if export:
        export.mkdir(parents=True, exist_ok=True)
    for i, program in enumerate(programs):
        p = select(plugin, program)
        assert p['format'] == 'umwelt.fauna.2' and p['program'] == i, program
        assert p['lyrics'].startswith('/') and 'mode' not in p and 'field' not in p
        profiles.add(p['species'])
        if p['duet'] > 0:
            profiles.add(p['partner'])
        if export:
            name = f"{i+1:03d} " + program.replace(' / ', ' - ')
            (export / (name + '.fauna')).write_text(json.dumps(p, indent=2) + '\n')
        audio = plugin([(bytes([144,60,102]),0.01),(bytes([128,60,0]),0.42)],
                       duration=.55, sample_rate=48000, buffer_size=137)
        assert audio.shape == (2,26400) and np.isfinite(audio).all()
        assert np.max(np.abs(audio[:,:474])) < 1e-5, program
        assert .00001 < np.max(np.abs(audio)) < .941, program
        assert read(plugin) == p, program
        if (i+1)%12 == 0:
            print('Passed through',i+1,program,flush=True)
    assert profiles == set(range(41))
    select(plugin, programs[0])
    check_piano(plugin)
    chosen = select(plugin, programs[24])
    plugin.voice = 'Human'
    plugin.tongue = .87
    plugin.decay_s = .61
    block=plugin.raw_state
    expect=read(plugin)
    select(plugin,programs[0])
    plugin.raw_state=block
    assert read(plugin)==expect and expect['species']==40 and abs(expect['decay']-.61)<.001
    assert abs(expect['tongue']-.87)<.001 and expect['lyrics']==chosen['lyrics']
    print('Passed edited host recall, human profile and lyric retention')


if __name__ == '__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('plugin',type=Path)
    parser.add_argument('--export',type=Path)
    args=parser.parse_args()
    test(args.plugin,args.export)
