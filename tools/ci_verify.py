"""Offline test wrapper for isolated, disposable GitHub-hosted machines only."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

if os.environ.get('GITHUB_ACTIONS') != 'true' or os.environ.get('RUNNER_ENVIRONMENT') != 'github-hosted':
    sys.exit('Run workstation tests via tools/silent-test.sh and Xvfb.')

root = Path('build-ci')
products = root / 'Fauna_artefacts' / 'Release'
env = dict(os.environ, FAUNA_RENDERER='software')
if sys.platform.startswith('linux') and Path('/dev/snd').exists():
    sys.exit('Use the isolated audio wrapper on Linux.')


def run(*cmd):
    print(' '.join(map(str, cmd)), flush=True)
    subprocess.run(cmd, env=env, check=True, timeout=420)


# The VM is the only display on Windows and macOS. Exercise the standalone
# before it opens an audio device and use in-memory MIDI and PCM throughout.
with tempfile.TemporaryDirectory() as home:
    env.update(HOME=home, XDG_CONFIG_HOME=home, APPDATA=home)
    run('ctest', '--test-dir', root, '-C', 'Release', '--output-on-failure', '-j2')
    run(sys.executable, 'tests/Host.py', products / 'VST3' / 'Fauna.vst3', '--export', root / 'exports')
    inspector = root / 'Release/inspect_voice.exe' if os.name == 'nt' else root / 'inspect_voice'
    run(inspector, root / 'screens', root / 'exports', 'archive/presets-v1', 'archive/presets-v2.0',
        'archive/presets-v2.1', 'archive/presets-v3.0')
    if sys.platform == 'darwin':
        target = Path.home() / 'Library/Audio/Plug-Ins/Components/Fauna.component'
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copytree(products / 'AU/Fauna.component', target)
        try:
            env['HOME'] = str(Path.home())
            run('auval', '-v', 'aumu', 'Fauv', 'Umwt')
        finally:
            shutil.rmtree(target)
