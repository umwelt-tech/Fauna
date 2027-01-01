"""Offline test wrapper for isolated, disposable GitHub-hosted machines only."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile
import time

if os.environ.get('GITHUB_ACTIONS') != 'true' or os.environ.get('RUNNER_ENVIRONMENT') != 'github-hosted':
    sys.exit('Run workstation tests via tools/silent-test.sh and Xvfb.')

root = Path('build-ci').resolve()
products = root / 'Fauna_artefacts' / 'Release'
env = dict(os.environ, FAUNA_RENDERER='software')
if sys.platform.startswith('linux') and Path('/dev/snd').exists():
    sys.exit('Use the isolated audio wrapper on Linux.')


def run(*cmd):
    print(' '.join(map(str, cmd)), flush=True)
    subprocess.run(cmd, env=env, check=True, timeout=420)


if sys.platform == 'darwin':
    # Use the user's standard Components path on this disposable runner.
    # The VM may have started its registrar before the first AU was installed.
    target = Path.home() / 'Library/Audio/Plug-Ins/Components/Fauna.component'
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists() or target.is_symlink():
        sys.exit('Expected an empty user installation on the Mac runner.')
    run('ditto', products / 'AU/Fauna.component', target)
    try:
        run('codesign', '--verify', '--strict', '--verbose', target)
        run('touch', target)
        subprocess.run(['killall', '-9', 'AudioComponentRegistrar'], env=env, timeout=10, check=False)
        time.sleep(3)
        run('auval', '-a')
        run('auval', '-v', 'aumu', 'Fauv', 'Umwt')
    finally:
        shutil.rmtree(target)


# The VM is the only display on Windows and macOS. Exercise the standalone
# before it opens an audio device and use in-memory MIDI and PCM throughout.
with tempfile.TemporaryDirectory() as home:
    env.update(HOME=home, XDG_CONFIG_HOME=home, APPDATA=home)
    run('ctest', '--test-dir', root, '-C', 'Release', '--output-on-failure', '-j2')
    bundle = products / 'VST3' / 'Fauna.vst3'
    run(sys.executable, 'tests/Host.py', bundle)
    inspector = root / 'Release/inspect_voice.exe' if os.name == 'nt' else root / 'inspect_voice'
    run(inspector, root / 'screens', 'presets', 'archive/presets-v1', 'archive/presets-v2.0',
        'archive/presets-v2.1', 'archive/presets-v3.0')
