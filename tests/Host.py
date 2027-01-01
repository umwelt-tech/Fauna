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


def test(bundle, export):
    plugin = pedalboard.load_plugin(str(bundle))
    programs = plugin.parameters['program'].valid_values
    names = plugin.parameters['voice'].valid_values
    assert len(names) == 41 and names[-1] == 'Human'
    assert len(programs) == len(set(programs)) == 328
    if export:
        export.mkdir(parents=True, exist_ok=True)
    for i, program in enumerate(programs):
        p = select(plugin, program)
        assert p['species'] == i % 41 and p['program'] == i, program
        assert p['mode'] == (0, 1, 2, 1, 1, 0, 4, 3)[i // 41]
        if export:
            name = f"{i+1:03d} " + program.replace(' / ', ' - ')
            (export / (name + '.fauna')).write_text(json.dumps(p, indent=2) + '\n')
        audio = plugin([(bytes([144,60,102]),0.01),(bytes([128,60,0]),0.42)],
                       duration=.55, sample_rate=48000, buffer_size=137)
        assert audio.shape == (2,26400) and np.isfinite(audio).all()
        assert np.max(np.abs(audio[:,:474])) < 1e-5, program
        assert .00001 < np.max(np.abs(audio)) < .941, program
        assert read(plugin) == p, program
        if (i+1)%41 == 0:
            print('Passed through',i+1,program,flush=True)
    select(plugin, programs[82])
    plugin.voice = 'Human'
    plugin.tongue = .87
    plugin.delivery = 'Steps'
    block=plugin.raw_state
    expect=read(plugin)
    select(plugin,programs[0])
    plugin.raw_state=block
    assert read(plugin)==expect and expect['species']==40 and expect['mode']==3
    assert abs(expect['tongue']-.87)<.001 and expect['lyrics']=='Follow the moon'
    print('Passed edited host recall, human profile and lyric retention')


if __name__ == '__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('plugin',type=Path)
    parser.add_argument('--export',type=Path)
    args=parser.parse_args()
    test(args.plugin,args.export)
