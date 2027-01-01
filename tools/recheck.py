"""Offline test wrapper for isolated, disposable GitHub-hosted machines only."""
from pathlib import Path
import getpass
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
    if sys.platform == 'darwin':
        target = Path.home() / 'Library/Audio/Plug-Ins/Components/Fauna.component'
        target.parent.mkdir(parents=True, exist_ok=True)
        # Finish writing the bundle before the registrar can observe it.
        pending = Path(home) / 'Fauna.component'
        shutil.copytree(products / 'AU/Fauna.component', pending)
        pending.rename(target)
        try:
            env['HOME'] = str(Path.home())
            # The registrar updates asynchronously when a component appears.
            # Refresh this disposable runner's cache if it missed the install.
            for attempt in range(16):
                if attempt == 4:
                    subprocess.run(['killall', '-u', getpass.getuser(), 'AudioComponentRegistrar'],
                                   env=env, check=False, timeout=10)
                listing = subprocess.run(['auval', '-a'], env=env, capture_output=True,
                                         text=True, timeout=60)
                if any(line.split()[:3] == ['aumu', 'Fauv', 'Umwt']
                       for line in listing.stdout.splitlines()):
                    print('Fauna registered with Core Audio', flush=True)
                    break
                time.sleep(1)
            # Always run the full validator. A scan alone cannot pass the test.
            run('auval', '-v', 'aumu', 'Fauv', 'Umwt')
        finally:
            shutil.rmtree(target)
