# Fauna · development handoff

Start Codex here. Read this file and run `git status --short --branch`. [README.md](README.md) is the musician’s guide. This is the standalone Fauna repository, a desktop instrument from Umwelt Technologies. The private GitHub repository is [umwelt-tech/Fauna](https://github.com/umwelt-tech/Fauna), branch `main`. Verify the active account and remote before pushing. The development commits for this revision are local. Super Synth is a separate project.

## Current direction

- The musician wants a single sample-free biomechanical instrument, playable as a real instrument and capable of singing words. Every species, including Human, shares the same model. A duet adds another instance. Preserve the original research, attribution, patches and fixtures.
- In Fauna 2 the musician explicitly replaced the five delivery modes, vowel selector, field imprint and factory bank. Type words or phonemes into Motor score, then Apply. All keys run the same kind of score. Avoid separate modes for singing, speech, raw calls or syllables.
- The main editor uses direct manipulation. Keep every parameter visual there. The full Advanced page exposes the complete parameter set together. The searchable preset browser occupies the full editor.
- Prefer focused commits. Avoid running many heavy tasks simultaneously. A previous long job froze the desktop. All automated tests and renders must use the isolated audio wrapper. GUI work requires a virtual display. Keep live preferences, build trees, credentials and recordings out of Git.
- The musician chose the natural history design A with the aged, three-dimensional keys from design D. Keep the rotating cutaway, visual editing, illustrated portraits and independent hardware preferences. Held vowels should keep moving and the voice box can combine anatomical features from different species.

## Current implementation

Fauna 2.1.0 uses C++20 and JUCE 8.0.15. The standalone and VST3 keep the Fauna identity, manufacturer `Umwt`, product `Fauv`, bundle `com.umwelt-tech.fauna`. Keep the v1 bundle separately for old sessions. All versions here share a VST3 class ID. Keep the earlier build for exact playback of old sessions. The new standalone uses `~/.config/umwelt-tech/Fauna-2.settings` on Linux. No existing user settings or installed VST3 need to be overwritten.

| Area | Files and behaviour |
| --- | --- |
| Motor commands | [Lyrics.cpp](src/Lyrics.cpp) compiles CMUdict English or slash-prefixed phones off the audio thread. Each fixed-capacity Line contains timing, stress, pitch and a Motor per phone. Motor encodes initial and final recruitment of 15 muscle groups and the interval of change. |
| Tissue and flow | [AnimalBody.cpp](src/AnimalBody.cpp), [Biomechanics.inc](src/Biomechanics.inc), [Singing.cpp](src/Singing.cpp) and [Fauna.cpp](src/Fauna.cpp) implement pressure-driven core and cover masses with contact, tension feedback, a loaded air chamber and turbulent flow. Species data and call contours affect mechanical controls. The runtime links the pronunciation dictionary and Wildlife.bin photographs. Folds.bin, previous spectral data and VocalShapes.inc are retained as source history only. |
| Mouth | The solver integrates muscle recruitment, displacement, velocity, contact and pressure. The preceding control frame’s mean valve excursion scales the mouth inlet. Back pressure reduces the drive across the valve. Constrictions, a nasal port, the palate, teeth or beak affect venting. Local flow and pressure loss drive turbulence and stop releases. A variable scattering tube propagates energy through 32 oral and 22 nasal sections. Two optional scattering branches couple a distensible air sac and a pressure-tensioned membrane to the oral waveguide. Beak and incisor projection adjust independently. A turbulent jet can strike the incisors during constriction. The mouth is the sole output path. |
| Performance | [Ensemble.cpp](src/Ensemble.cpp) gives each MIDI note its own fixed score, valve, mouth and pressure envelope. The control period is 16 samples, independent of host buffers. The score holds the final vowel at 78% until release. Each note keeps changing respiratory support, stretch, jaw position, tongue reach and nasal opening with its own flow-sensitive cycle in Singing.cpp. The pitch contour relaxes towards its moving centre. Key-up allows up to 420 ms for the coda. A short note can end a phrase early. Every key starts at the beginning. A fully decayed struck note frees its slot even under pedal. There are 16 slots, two per duet. |
| State | [Plugin.cpp](src/Plugin.cpp) exposes 40 host parameters including the two profiles. Teeth, Beak, Sac and Membrane were appended after Volume. Patches missing these fields inherit the old outlet type and closed side branches. Host and file state use `umwelt.fauna.2` JSON and the text to recompile. Existing notes keep their original score. A v1 import translates a single-vowel delivery to a slash command, keeps other text and supplies new dynamics defaults. Legacy program indices and delivery automation have no exact mapping. |
| Interface | [Editor.cpp](src/Editor.cpp) hosts Profiles.inc, Sculpt.inc, Performance.inc, Advanced.inc, Browser.inc, Settings.inc and About.inc. Instrument diagrams share JUCE parameters with the Advanced controls. The standalone accepts the bounds assigned by the window manager and centres its scaled panel inside them. The plug-in retains its fixed aspect ratio. The timeline plots four motor commands. Scrubbing silently approximates the local response from the preceding and selected command at nominal pressure. In playback the geometry, pressure and airflow readings come from the foreground note. The Live graph tracks the last two seconds of the foreground voice. Motion and Duet are schematic. |
| Cutaway | [Plate.inc](src/Plate.inc) builds swept 3D triangle meshes and rasterises a section with a depth buffer on the CPU. JUCE composites that image with the rest of the editor using OpenGL by default. Anatomy, Tissue and Voice box share a camera. Drag to orbit, scroll to zoom around the pointer, Shift-drag to pan when zoomed and double-click the background to reset. Camera and enlargement are editor-local. Rapid valve and membrane motion is represented by measured excursion, contact and vibration strength. |
| Artwork | [Atlas.inc](src/Atlas.inc) uses XCharter, included with its licence. [Keybed.inc](src/Keybed.inc) draws cached procedural ivory, ebony and key travel in JUCE's MIDI hit regions. [Five original sheets](art/atlas) cover all 41 profiles. Photographs and hover credits remain available in the gallery. |
| Preferences | [Settings.inc](src/Settings.inc) saves renderer, refresh rate, typing octave and virtual key velocity separately in `Fauna-2-desktop.settings` and `Fauna-2-plugin.settings` under the same directory as the standalone settings. Each new window reads these defaults. Changes apply to the current editor, independently of preset and host state. The standalone calls the JUCE device chooser via [DesktopAudio.h](src/DesktopAudio.h). OpenGL is the default. [RendererSupport.cpp](src/RendererSupport.cpp) checks GLX before OpenGL attachment. If the first render callback fails to arrive for a visible editor, it falls back to software drawing for that window. Manual choices persist immediately. `FAUNA_RENDERER=software` or `opengl` overrides startup. |
| Identity | Click the Fauna header mark or the company logo on Settings to open [About.inc](src/About.inc). It uses the JUCE version macro and editor compilation date and time. Copy details includes the wrapper, operating system, renderer and audio configuration. [brand](brand) holds the original striped eye and both wordmarks in Bitstream Charter Bold as outlined SVGs. Keep the accompanying Bitstream notice. Only two of the eight bands reach the pupil. |
| Factory sounds | [Presets.cpp](src/Presets.cpp) defines 24 instrument counterparts followed by 24 Explorations. The bank includes all 41 profiles across solo and partner positions. Thrush Piano is the initial sound. [presets](presets) contains the current host exports, [archive/presets-v2.0](archive/presets-v2.0) the previous 48 patches and [archive/presets-v1](archive/presets-v1) the original 328 patches. All 48 current sounds support sustained movement. The browser uses stable program indices, multi-term search, 12 intersecting tags, two collections and six sortable columns. |

## Scope of the biomechanics

[Articulation.md](docs/Articulation.md), [Animal-Anatomy.md](docs/Animal-Anatomy.md) and [Singing-Research.md](docs/Singing-Research.md) describe the model. A timed motor command specifies muscle recruitment. Forces and contact determine the movement. A closure can store pressure and produce a turbulent transient as it opens. There are no prerecorded sounds or programmed burst envelopes. Acoustic propagation is still necessary to compute the sound radiated by the body.

This is a reduced physical simulation. Motor commands, anatomical parameters and timing are designed approximations. Profiles share a speech-capable mouth and use effective tissues even for insects. The pressure chamber exchanges averaged valve opening and pressure at control rate. Stochastic turbulence models unresolved eddies. The model does not resolve individual muscle fibres, every air vortex or full 3D anatomy. Do not claim a perceptual match to real animals, words or conventional instruments without listening tests.

## Build and verify

The local Release tree is `build-release`. JUCE comes from a pinned archive with SHA-256 validation. Rebuild explicitly after edits. `./run.sh` launches a live desktop window and builds only if missing. The prebuilt executable is `build-release/Fauna_artefacts/Release/Standalone/Fauna`. The entire VST3 bundle lives beside Standalone in `VST3/Fauna.vst3`.

On Linux install Bubblewrap, PulseAudio tools, Xvfb and xauth for testing. On this workstation, if xvfb-run is missing, append `$PWD/../Super Synth/build/desktop-port/x/usr/bin` to PATH for the unpacked display utilities. This is only a local convenience. No source dependency points there.

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=3
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target Fauna_Standalone Fauna_VST3 voicetest check_source check_mechanics inspect_voice
bash tools/silent-test.sh xvfb-run -a -s '-screen 0 1920x1200x24 +extension GLX' ctest --test-dir build-release -C Release -j2 --output-on-failure
FAUNA_RENDERER=software bash tools/silent-test.sh xvfb-run -a build-release/inspect_voice build-release/screens presets archive/presets-v1 archive/presets-v2.0
python3 tools/check_assets.py
```

For the Linux startup regression run `bash tests/Startup.sh` after building. It starts its own isolated Xvfb display without GLX, uses a temporary home and i3 configuration, and checks actual instrument and browser pixels at 3840×2114. It requires i3, i3-msg, xdotool and Python Pillow with XCB. Keep this check separate from the software-only component snapshots. The previous build could leave a black tiled window or crash without GLX while still passing those snapshots.

Run `bash tests/Rendering.sh` for default OpenGL startup, live animation in both renderers, live switching, preference recall, overrides and restoring defaults. It also needs xwininfo and Mesa GLX. Both scripts use the silent wrapper and a virtual display. These checks exercise software OpenGL through Mesa. Physical GPU acceleration remains unverified. The component test covers local preferences, reset, About navigation and preservation of pending text and filters. The VST3 editor was also inspected on Xvfb with Pedalboard. That host's editor helper needed a test-only Xlib error handler for two requests on window 0 during startup. The plug-in has no Xlib error override.

The wrapper isolates devices, desktop audio sockets and networking. Fix any isolation errors before testing. Use a temporary HOME inside the wrapper for standalone smoke tests. The editor test can take just a screenshot directory or the current and archived patch directories after it to verify file recall.

Optional host tests use NumPy and Pedalboard 0.9.26. The demo also needs ffmpeg. The local environment is `build-release/qa`.

```sh
export PYTHONPATH=build-release/qa
bundle=build-release/Fauna_artefacts/Release/VST3/Fauna.vst3
bash tools/silent-test.sh python3 tests/Host.py "$bundle" --export build-release/export-v2.1
diff --brief --recursive presets build-release/export-v2.1
bash tools/silent-test.sh python3 tools/showcase.py "$bundle" build-release/demo21 build-release/voicetest
bash tools/cutaway.sh build-release/demo21/Cutaway.mp4
```

For level calibration run `bash tools/silent-test.sh build-release/voicetest --measure >build-release/meter.log`, then `python3 tools/levels.py build-release/meter.log >build-release/trims.inc`. The measurement forces a neutral −7 dB in a patch copy and tests nine keys from C2 to C6. The tool uses the median stereo RMS and the loudest peak. Review changes before replacing src/Levels.inc. Rebuild and regenerate exports intentionally.

## Verification and listening

- The Linux Release standalone and VST3 built and all four CTest targets passed. Tests cover physical closures, airless silence, pressure-driven releases, nasal venting, tongue flutter, measured pitch, sample rates, deterministic host block splits, the whole bank, pedal, stealing, score release, UI interactions and recall. The standalone opened on a private Xvfb display. All 40 photographs passed the credit and hash audit.
- Pedalboard rendered every VST3 program and recalled edits. The test also checks Thrush Piano attack, sensitivity to velocity, decay and pitch at C3, C4 and C5. Pedalboard can replay a stale parameter cache on reset after setting its program property. The host test refreshes the cache with the raw state. The editor loaded all 48 current, 48 v2.0 and 328 v1 exports. The editor and voice tests verify camera movement, zoom, all four extra anatomical controls, legacy defaults via the export check and continued movement past the initial attack.
- The offline sampler produces a dry 65-second VST3 demonstration, `Instruments.flac`, with an original piano miniature first and the experimental instruments beginning at 0:31. `Words.flac` uses the same core engine through voicetest for four five-second solo takes of “Follow the moon” at A3. The clips are level matched. Neither file is used for synthesis.
- The optional 16-second video capture in tests/Performance.inc sends MIDI and pointer events to a real offline editor. It shows Thrush Piano, Velvet Throat solo with “Follow the moon”, Burr and Bloom and Glass Alphabet. The temporary raw image stream requires about 1.5 GiB. The helper runs with isolated audio and Xvfb and muxes stereo PCM with the 25 fps render.
- Pending evaluation includes intelligibility, musical feel, resemblance to acoustic instruments, hardware OpenGL and audio interfaces, other DAWs and other operating systems. Do not initiate speaker playback for automatic checks.
