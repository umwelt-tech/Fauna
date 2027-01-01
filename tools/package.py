"""Make distribution archives from native Release products on a POSIX machine."""
import argparse
import hashlib
from pathlib import Path
import plistlib
import re
import shutil
import tarfile
from tempfile import TemporaryDirectory
import zipfile

root = Path(__file__).resolve().parents[1]
version = re.search(r'project\(Fauna VERSION ([\d.]+)', (root / 'CMakeLists.txt').read_text())[1]
title = f'Fauna-{version}'
guide = f'https://github.com/umwelt-tech/Fauna/tree/v{version}'
platforms = {
    'Linux-x64': ('Fauna', 'x86_64-linux/Fauna.so', '''Linux x86-64
Extract the archive. Run ./Fauna from the extracted folder.
For VST3, copy the entire Fauna.vst3 folder to ~/.vst3 and rescan in your host.
If the display driver has trouble starting, run FAUNA_RENDERER=software ./Fauna.'''),
    'Windows-x64': ('Fauna.exe', 'x86_64-win/Fauna.vst3', r'''Windows x64
Extract the ZIP. Run Fauna.exe. This build is unsigned.
For VST3, copy the entire Fauna.vst3 folder to the VST3 folder your DAW scans,
usually C:\Program Files\Common Files\VST3, and rescan in your host.'''),
    'macOS-universal': ('Fauna.app', 'MacOS/Fauna', '''macOS 13 or later, Apple silicon and Intel
Extract the ZIP and copy Fauna.app to Applications.
For VST3, copy Fauna.vst3 to ~/Library/Audio/Plug-Ins/VST3.
For Audio Units, copy Fauna.component to ~/Library/Audio/Plug-Ins/Components.
Restart your host and rescan. The bundles are ad hoc signed and have no Apple
notarization. macOS may ask for approval or block a downloaded copy.''')
}


def copy(src, dst):
    dst.parent.mkdir(parents=True, exist_ok=True)
    if src.is_dir():
        shutil.copytree(src, dst, symlinks=True)
    else:
        shutil.copy2(src, dst)


def prepare(target, products, platform, juce):
    app, module, directions = platforms[platform]
    bundle = products / 'VST3/Fauna.vst3'
    vst = bundle / 'Contents' / module
    standalone = products / 'Standalone' / app
    if not vst.is_file() or not standalone.exists():
        raise FileNotFoundError(f'Incomplete {platform} build in {products}')
    info = (bundle / 'Contents/Resources/moduleinfo.json').read_text(encoding='utf-8-sig')
    if not re.search(r'"Version"\s*:\s*"' + re.escape(version) + '"', info):
        raise ValueError('Wrong plug-in version')
    copy(standalone, target / app)
    copy(bundle, target / 'Fauna.vst3')
    if platform == 'macOS-universal':
        copy(products / 'AU/Fauna.component', target / 'Fauna.component')
        for name in (app, 'Fauna.vst3', 'Fauna.component'):
            contents = target / name / 'Contents'
            metadata = plistlib.loads((contents / 'Info.plist').read_bytes())
            exe = contents / 'MacOS' / metadata['CFBundleExecutable']
            if metadata['CFBundleShortVersionString'] != version or not exe.stat().st_mode & 0o111:
                raise ValueError(f'Invalid bundle {name}')
    for name in ['README.md', 'docs', 'presets', 'archive', 'examples', 'vendor/xcharter/NOTICE.txt',
                 'vendor/cmudict/LICENSE', 'vendor/cmudict/README.md', 'brand']:
        copy(root / name, target / name)
    # Wolf.png is a historical screenshot of the original v1 browser.
    (target / 'docs/Wolf.png').unlink(missing_ok=True)
    if len(list((target / 'presets').glob('*.fauna'))) != 80:
        raise ValueError('Expected 80 presets')
    notices = {'LICENSE.md': 'JUCE.md', 'modules/juce_core/zip/zlib/LICENSE': 'zlib.txt',
               'modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt': 'VST3.txt',
               'modules/juce_audio_formats/codecs/flac/Flac Licence.txt': 'FLAC.txt',
               'modules/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt': 'Ogg-Vorbis.txt',
               'modules/juce_graphics/fonts/harfbuzz/COPYING': 'HarfBuzz.txt',
               'modules/juce_graphics/image_formats/jpglib/README': 'IJG.txt',
               'modules/juce_graphics/image_formats/pnglib/LICENSE': 'libpng.txt',
               'modules/juce_graphics/unicode/sheenbidi/LICENSE': 'SheenBidi.txt'}
    if platform == 'macOS-universal':
        notices['modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt'] = 'AudioUnitSDK.txt'
    for path, name in notices.items():
        copy(juce / path, target / 'Licenses' / name)
    gl = (juce / 'modules/juce_opengl/opengl/juce_gl.h').read_text()
    start = gl.index('/*', gl.index('// BEGIN_GLEW_LICENSE'))
    (target / 'Licenses/GLEW.txt').write_text(gl[start:gl.index('*/', start) + 2] + '\n')
    copy(root / 'vendor/cmudict/LICENSE', target / 'CMUdict-LICENSE.txt')
    readme = target / 'README.md'
    readme.write_text(re.sub(r'\]\((CONTEXT\.md|\.github/[^)]+|tools/[^)]+)\)',
                             lambda match: f']({guide}/{match[1]})', readme.read_text()))
    for doc in (target / 'docs').glob('*.md'):
        # Source links in the listening guide remain usable in binary packages.
        doc.write_text(doc.read_text().replace('](../src/', f']({guide}/src/')
                       .replace('](../sound/', f']({guide}/sound/')
                       .replace('](../tests/', f']({guide}/tests/')
                       .replace('](../tools/', f']({guide}/tools/'))
    (target / 'Start here.txt').write_text(f'''Fauna {version}    Umwelt Technologies
{directions}

Use Settings in the standalone to choose your audio device and MIDI input.
In a DAW, create an instrument track. The host manages audio and MIDI.
The browser has 80 sounds built in. The presets folder contains editable copies.

Open Presets and select Oddities. Hold D4 on 053 Watch Beetle. Play 057 Cellar
Dragon below middle C. For 080 Last Eclipse, build a low chord one note at a time.
Open Words on 064 Salt Cathedral, type Follow the moon and press Apply.
Hold a note, release it for the closing sound, then Detach to hear the natural call.

Duet has been removed. A saved partner voice will no longer play. Back up older
sessions and keep your previous version outside the scan path for exact recall.
The archive folder holds previous banks. The guide and credits are in README.md.
This software is based in part on the work of the Independent JPEG Group.

Source and build instructions
{guide}
''', encoding='utf-8')


def build(args):
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    label = title + '-' + args.platform
    archive = out / (label + ('.tar.gz' if args.platform == 'Linux-x64' else '.zip'))
    with TemporaryDirectory(dir=out) as scratch:
        stage = Path(scratch) / label
        prepare(stage, args.products.resolve(), args.platform, args.juce.resolve())
        files = sorted(stage.rglob('*'))
        if any(path.is_symlink() or path.suffix.lower() in ('.pdb', '.ilk', '.obj', '.log', '.settings')
               for path in files):
            raise ValueError('Review unexpected files before packaging')
        temp = Path(scratch) / archive.name
        if args.platform == 'Linux-x64':
            with tarfile.open(temp, 'w:gz', format=tarfile.PAX_FORMAT) as bundle:
                for path in [stage] + files:
                    info = bundle.gettarinfo(str(path), str(path.relative_to(stage.parent)))
                    info.uid = info.gid = 0
                    info.uname = info.gname = 'root'
                    if path.is_dir():
                        bundle.addfile(info)
                    else:
                        with path.open('rb') as f:
                            bundle.addfile(info, f)
            with tarfile.open(temp) as bundle:
                for name in bundle:
                    if name.isfile() and bundle.extractfile(name).read() != (stage.parent / name.name).read_bytes():
                        raise ValueError(name.name)
        else:
            with zipfile.ZipFile(temp, 'w', zipfile.ZIP_DEFLATED) as bundle:
                for path in files:
                    bundle.write(path, path.relative_to(stage.parent))
            with zipfile.ZipFile(temp) as bundle:
                for member in bundle.infolist():
                    path = stage.parent / member.filename
                    if path.is_file() and (bundle.read(member) != path.read_bytes() or
                            (member.external_attr >> 16) & 0o111 != path.stat().st_mode & 0o111):
                        raise ValueError(member.filename)
        temp.replace(archive)
    print(hashlib.sha256(archive.read_bytes()).hexdigest(), archive.name, sep='  ')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('platform', choices=platforms)
    parser.add_argument('products', type=Path, help='Folder containing Standalone, VST3 and on Mac AU')
    parser.add_argument('--juce', type=Path, default=root / 'build-release/_deps/juce-src')
    parser.add_argument('--out', type=Path, default=root / 'release' / title)
    build(parser.parse_args())
