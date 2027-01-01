# Fauna · development handoff

## Open this project

Start Codex in the folder that contains this file, run `git status --short --branch`, and read [README.md](README.md) for playing instructions. This is the independent **Fauna** instrument from **Umwelt Technologies**. Development of the animal voice instrument now belongs here.

The private GitHub repository is [umwelt-tech/Fauna](https://github.com/umwelt-tech/Fauna). Its branch is `main`. It starts with its own initial commit. Super Synth remains a separate sibling project with its own repository and history. There's no need to open it, copy an old build or have access to its repository to develop Fauna.

## What the musician wants

- A playable, convincing animal voice instrument. Realistic vocal production, expressive sustained pitch and clear sung words have priority. Keep the desktop plug-in central.
- Human is another profile. Each profile should be able to sing the same lyric with its own excitation, timing and anatomy. Preserve the raw calls too. Aim for unfamiliar but controllable voices as well as realistic ones.
- Keep the general-purpose synth engines, classic emulations, percussion, sample players, external agent, web interfaces and unrelated tools out of this project. Super Synth remains independent. A second singer is another instance of the shared model.
- Keep the editor direct. The musician likes interactive anatomy, visible airflow, named controls, clear modulation speed and shallow navigation. Keep useful controls close to the sound they affect.
- The user prefers frequent, meaningful commits. This repo was deliberately created as one fresh initial commit. Verify the active GitHub account and remote before pushing. Keep secrets and private chat logs out of the repo.
- The user previously experienced a desktop freeze during long jobs. Avoid running many expensive tasks simultaneously. Clean up disposable intermediates between major jobs. Use available CPU and RAM sensibly without imposing unnecessary restrictions. Tests should be silent.

## What is implemented

Fauna 1.0.0 uses C++20 and JUCE 8.0.15. It has a fresh VST3 identity, manufacturer `Umwt`, product `Fauv`, bundle `com.umwelt-tech.fauna`. It shares a display name with a late Super Synth trial. Linux standalone preferences live under `~/.config/umwelt-tech`. Older .super files and VST3 sessions require the older project.

| Area | Files and design |
| --- | --- |
| Sources | `src/Fauna.*`, `Singing.*`, `Field.*` and `sound/` contain species gestures, excitation tables, held-note control and wildlife spectral imprints. The original 40 profiles include multiple calls of some species. Human is profile index 40 and has its own gesture, posture, articulation and anatomy. It has no field recording. |
| Mechanics | `AnimalBody.*` and `Biomechanics.inc` model paired tissues, pressure, airways and projection. `anatomy()` in `Ensemble.cpp` maps voice profiles onto a compact set of starting geometries. Some are estimates shared across species. |
| Language | `Lyrics.cpp` and `Lyrics.h` adapt the English CMUdict lookup, timing and phone gestures. The shared variable-area mouth uses 32 oral cells, a 22-cell nasal branch, pressure-wave scattering, a moving constriction, filtered frication and release bursts. A leading slash selects phonetic input. `VocalShapes.inc` contains log-area knots. Text is compiled away from the audio callback. |
| MIDI | `Ensemble.cpp` gives each note its own source, articulator, score, envelope and pitch state. Each instance uses that animal's excitation and resonated signal to drive the articulator. Anatomy, pitch and tongue controls also affect the source and tract. The model updates every 16 samples, independent of host buffers. There are 16 preallocated voice slots. Each duet uses two. |
| State | `Plugin.cpp` exposes 37 controls, a program list and a versioned JSON `.fauna` format. Lyrics and control values are saved with the host. The lyric cursor and active notes are performance state. Existing notes retain the line and delivery they started with. Retrigger after editing lyrics. |
| Editor | `Editor.cpp` and `Sculpt.inc` build one resizable page using JUCE Graphics and an optional OpenGL context. The diagram is schematic. Live values come from the foreground note. A virtual display and software mode were used for screenshots. |
| Bank | `Presets.cpp` generates eight collections of 41 patches with unique names. `Levels.inc` contains gain trims measured on held C4. `presets/` contains portable exports of the same 328 sounds. There are no legacy factory programs. |

## How much of a word comes from biomechanics?

The musician specifically asked about this distinction. No recorded words or external speech service are used. In the lyric modes, `tract::compile` produces a timed score. `tract::pose` prescribes vowel area curves, constriction positions, nasal opening, voicing and release timing. For example, `/ m uw n` closes the mouth near the lips with nasal coupling, shifts into a rounded vowel, then closes near the tongue tip with nasal coupling.

The profile's pitched source can mix in simulated vocal tissue and airway motion. See `Voice::next` in [Fauna.cpp](src/Fauna.cpp) and the tissue code in [Biomechanics.inc](src/Biomechanics.inc). [Ensemble.cpp](src/Ensemble.cpp) sends the source and some of its resonated signal into the shared articulator, then mixes the articulated and direct paths. [Lyrics.cpp](src/Lyrics.cpp) propagates waves through the changing mouth. It injects shaped noise for fricatives and stop bursts. Some phoneme gestures also move the animal model's tongue and nasal controls.

These are prescribed gestures and acoustic approximations. The shared articulator is based on human speech shapes. It does not solve species-specific tongue and lip muscles or compute consonant turbulence directly from local pressure and flow. A future biomechanical speech pass could start by deriving release energy from the pressure across a closure and comparing renders with the current burst envelope. Keep the control and acoustic paths distinct when describing what the model actually simulates.

## Build and test

Use the commands in README.md. The local Release tree is `build-release`. JUCE is fetched by a pinned archive with a SHA-256 check. The prebuilt local executable is `build-release/Fauna_artefacts/Release/Standalone/Fauna`. Run `./run.sh` only when a live launch is wanted. It builds if missing. After source edits, explicitly rebuild. The VST3 bundle lives beside Standalone in `VST3/Fauna.vst3`.

For Linux tests, install Bubblewrap, PulseAudio tools, Xvfb and xauth. On the original workstation, if xvfb-run is missing from PATH, the unpacked Xvfb tools in the sibling folder `../Super Synth/build/desktop-port/x/usr/bin` were available during the first run. This is an optional local test convenience. No source dependency points there.

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=4
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target Fauna_Standalone Fauna_VST3 voicetest inspect_voice
bash tools/silent-test.sh xvfb-run -a -s '-screen 0 1920x1200x24 +extension GLX' ctest --test-dir build-release -C Release -j2 --output-on-failure
FAUNA_RENDERER=software bash tools/silent-test.sh xvfb-run -a build-release/inspect_voice build-release/screens
python3 tools/check_assets.py
```

The silent wrapper isolates physical devices, desktop audio sockets and the network. If isolation fails, fix the test environment before trying again. The audio engine tests and file renders do not need physical audio.

Optional external-host tests use Python with NumPy and Pedalboard 0.9.26. The sampler also needs ffmpeg. A prepared test environment on the original machine can be used with `PYTHONPATH=build-release/qa`.

```sh
export PYTHONPATH=build-release/qa
bundle=build-release/Fauna_artefacts/Release/VST3/Fauna.vst3
bash tools/silent-test.sh python3 tests/Host.py "$bundle" --export build-release/export
bash tools/silent-test.sh python3 tools/showcase.py "$bundle" build-release/demo
```

Compare the exported files against `presets/` after changes and regenerate intentionally. For recalibration start with all trims at −7 dB. Run `build-release/voicetest` to a text log, then run `python3 tools/levels.py log-file` and review the table before replacing `src/Levels.inc`. Applying that tool to an already-trimmed bank will miscalculate gains.

## Verification and remaining work

- Linux Release built from the pinned JUCE download. Both CTest targets passed. Tests include all 328 programs, different buffer sizes, 32/44.1/48/96 kHz coverage, alternate words on each profile, release, stepping, pedal, stealing, rejection of invalid lyrics, browsing and state restoration. The standalone opened in a silent virtual display. Nothing was installed over the user's old VST3.
- The external VST3 host rendered and checked all 328 programs and recalled a modified patch. Pedalboard 0.9.26 can replay stale knob values on a reset after assigning its program property. The test explicitly refreshes that host's cache via the raw state. Check other DAWs independently. Windows, macOS, hardware OpenGL performance and real audio interfaces were not verified.
- The instrument is experimental. English intelligibility, identity through consonants and the anatomical accuracy of each species need listening and measurement. No claim of indistinguishability is warranted. The user has not yet supplied feedback on this independent build.
- A useful next pass would compare the same line in multiple registers and profiles, tune vowel radiation, nasal transitions and stop releases, and improve the most distinctive source geometries. Check expression under legato, voice stealing and fast automation. Keep the existing five delivery modes and the shared engine. These are suggestions for discussion, not additional assigned tasks.
- The 58-second demonstration compares Human, Timber Wolf, Raven, House Cat and Humpback singing “Follow the moon” from 0:10 through 0:25. The signal comes from the built VST3 with level matching and fades between takes. See the local release folder for the demo and track list.
