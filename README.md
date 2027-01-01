# Fauna 2.1

**Umwelt Technologies** · Standalone instrument and VST3 · C++20 / JUCE

Fauna turns animal voices into playable instruments. Press a key to drive vibrating tissue, air and a moving mouth. All 41 profiles, including Human, use the same model. The instrument synthesises the sound during playback. There are no recorded notes, speech samples, excitation tables or field recording imprints in the signal path.

## Start playing

Run `./run.sh` in the source checkout or `./Fauna` in the Linux package. Use **Options** in the standalone to choose your audio device and MIDI keyboard. Click **Audition** for a repeating phrase or use the on-screen keys. **Stop** silences all voices.

The first patch is **001 Thrush Piano**. Play a broken chord, first softly and then firmly. A Hermit Thrush supplies the paired valves. A fast rise in pressure gives the attack. As the pressure falls and the tongue moves, the tone softens. Hold the chord past the strike. Each bird takes its own time to push more air, adjust its tongue and relax the folds. Watch the short **Live** traces beside the score. The ivory and ebony keys sink under a note and lift on release.

![Thrush Piano and the editable voice, motor score and pressure envelope](docs/Instrument.png)

## Settings and build details

Open **Settings** to try changes on the piano. The standalone and plug-in remember their own choices on this computer. Loading a preset leaves these preferences alone.

- **Renderer** defaults to OpenGL. Fauna uses software drawing if OpenGL is unavailable or fails to start. You can also select Software directly. Your choice is saved immediately. The graphics driver determines whether OpenGL uses hardware acceleration.
- **Animation refresh rate** sets how often the moving diagrams update. Choose 12, 24 or 48 Hz. Audio processing runs independently.
- **Computer keyboard** sets the note played by A. The piano shows the rest of the mapping. Choose Off to stop typing keys from playing notes. Some hosts reserve letter keys for shortcuts.
- **Key velocity** follows click position or uses a fixed level for both clicks and typing. Your MIDI keyboard keeps its own velocity response.
- **Audio & MIDI** shows the sample rate and block size. The standalone opens the device chooser here. In a DAW, configure devices in the host.

Click the **logo beside Fauna** or the Umwelt Technologies logo in Settings to see the version, build time, format, system, renderer and audio details. **Copy details** puts that information on your clipboard. Press Escape or click **Back** to return.

![Editor settings with a computer keyboard map](docs/Settings.png)

## Find a sound

Open **Presets** or click the current program name. The browser fills the editor. Search by number, instrument, family, animal, words or description. Combine tags to require all of them. Try **Warm** and **Sustained** together. Click any heading to sort and click it again to reverse the order. Select a row to load it. The bottom of the browser gives a playing suggestion. Double-click to recall the factory sound and go back. Escape returns with the current selection.

![Full preset browser with filters and sortable columns](docs/Browser.png)

| Collection | Try | How to play it |
| --- | --- | --- |
| Instruments 001–024 | 005 Nylon Guitar | Play short arpeggios with the River Otter. |
| | 011 Timber Cello | Let the wolf swell into a low melody. |
| | 013 Silver Flute | Try the Common Loon in the upper register. |
| | 021 Cuckoo Marimba | Alternate low fourths and fifths with a light touch. |
| Explorations 025–048 | 029 Countercurrent | Let a chord drift through a Humpback's changing mouth shape. |
| | 034 Ember Count | Hold a key through the Cicada’s repeated closures. |
| | 042 Burr and Bloom | Listen for the Raven's loose tongue tip turning into an open vowel. |
| | 048 Last Light | Hold the vowel, then release into the final hum. |

All [48 factory patches](presets) have been revoiced, including 13 duets. The program numbers and names are unchanged. If an old session opens with a saved sound, select its program in **Presets** to hear the new interpretation. Save your edits first.

The [2.0 patches](archive/presets-v2.0) retain their parameter values when opened. Missing outlet controls follow the original profile and the two new side branches start at zero. The newer performance model changes how these sounds move. Keep the previous binary for exact playback.

**Save** writes editable JSON with the extension `.fauna`. **Open** validates the entire patch before applying it. If you have the original version, keep it for exact session recall. The [archived v1 patches](archive/presets-v1) can be imported as starting points. Their delivery settings, field imprint, automation and original sound cannot all be reproduced in this engine.

## Make the voice say something

1. Load **045 Velvet Throat**. Type **Follow the moon** into **Motor score** and press Enter or **Apply**.
2. Hold A3. The score follows the phrase and sustains the final vowel. Release to hear the closing consonant. Short notes cut the phrase short. Set **Sustain** to zero to let a struck patch die away under your finger.
3. Click the large portrait and choose a different [animal](docs/Voices.png). **Field photographs** switches between photographs and illustrations. Play the same phrase again. The voice changes while the text and settings stay in place.
4. Try `/ m uw n` to spell “moon” with [phonemes](docs/Phonemes.md). Drag across the score to inspect the movement silently. Drag **Pace** to change the timing and **Diction** to change the force of articulation.

English spelling uses a local pronunciation dictionary. A leading slash accepts space-separated phoneme codes in either case. Use `_` for a rest. The limit is 240 UTF-8 bytes and 128 sounds. An invalid line leaves the playing score unchanged. Escape in the text field restores the applied line. Each new key starts the current score from its beginning. Held notes keep their own score.

![Wolf playing the phonetic score for moon](docs/Moon.png)

## Edit by moving the instrument

Drag a point or its label. The pointer shows the axis. Hold Shift for fine adjustments or double-click to reset. The five views let you change the voice as it plays.

In **Anatomy**, **Tissue** and **Voice box**, drag the space between the handles to rotate and tilt. Scroll over a detail to zoom. Shift-drag the background to pan while zoomed in. **Enlarge** keeps the keyboard in reach. Escape restores the full page. Double-click the background or use **Reset view** to centre the cutaway.

The illustrated portrait identifies the profile. The moving cutaway follows the foreground voice. **Sound** shows the active phoneme. The graph under the score shows the commands and **Live** shows the last two seconds of actual motion. The drawings enlarge small changes and show the average fold opening over many vibrations.

- **Anatomy** shows the folds, throat, nasal branch, tongue, jaw and outlet. The blue strokes follow moving air.
- **Tissue** shows the vibrating margins, the second valve, chamber loading and friction.
- **Motion** illustrates the pitch contour. Raise **Motion** and **Contour** to encourage wider changes of shape. Lower **Pitch lock** to let the call bend farther around each note. Each note has its own timing.
- **Duet** lets you choose a partner, borrow its motion or bring in a second voice. The distance between voices represents stereo width and the height difference represents pitch interval. Start a new note to add the second voice.
- **Voice box** lets you combine teeth, beak, an air sac, a vibrating membrane, nasal port and twin folds in any profile.
- **Pressure envelope** controls the rise, decay, held level, release and output. The moving line shows the current envelope.

**Advanced** puts both profile choices, the text field and all 38 numeric parameters on one page. Click a value to type it directly. The knobs, diagrams and host automation share the same parameters.

![Advanced view with every parameter visible](docs/Advanced.png)

Pitch bend spans two semitones either way. CC1 adds vibrato, CC11 controls expression, CC64 holds notes and channel pressure increases effort. There are 16 voice slots. A duet uses two.

## Build an imaginary animal

Start with **042 Burr and Bloom**. The raven has teeth inside its bill. Hold a note and watch the air sac expand. Drag **Air sac** and **Membrane** down to zero to hear the unbranched throat. Bring the sac back, then raise **Membrane** to hear its edge vibrate against the air column. For a close look at the teeth, try `/ f aa s iy` and play the same note with **Teeth** low and high. Save your new voice as a patch.

![Rotated cutaway of a toothed bill, membrane and side sac](docs/VoiceBox.png)

## What the model simulates

Each timed instruction recruits groups of muscles. Elasticity, mass, damping, contact and pressure determine how the tissue actually moves. Airflow through the changing gaps drives the vibrating source and turbulence. Air trapped behind a closure can generate a transient when the closure opens. Pressure waves then travel through the deforming oral and nasal passages.

These are reduced physical models. The pronunciation rules and motor commands are designed, and turbulent eddies are approximated statistically. The shared anatomy adapts some species imaginatively, especially insects. The 3D surfaces illustrate a reduced solver. Fauna builds and shades their triangle meshes on the CPU, then JUCE composites the page with the selected renderer. Animal identity, resemblance to a particular instrument and intelligibility vary with pitch and settings. See the [articulation notes](docs/Articulation.md) and [valve mechanics](docs/Animal-Anatomy.md).

## Linux build and launch

In the extracted Linux binary package, run `./Fauna`. In a source checkout, run `./run.sh` from this folder. It builds on first launch if the standalone is missing. The app starts with audio enabled. The standalone fits its controls and keyboard inside the window, including tiled layouts.

Fauna keeps device and session settings in `~/.config/umwelt-tech/Fauna-2.settings`. Separate files named `Fauna-2-desktop.settings` and `Fauna-2-plugin.settings` hold editor preferences. If a saved OpenGL choice causes display trouble, launch with `FAUNA_RENDERER=software ./run.sh`, then click **Software** in Settings. For a plug-in, start the host with the same environment variable. Unset it for normal use. `FAUNA_RENDERER=opengl` also overrides the saved choice at launch. When the display lacks a compatible GLX visual, Fauna uses software drawing.

A source build requires CMake 3.22 or newer, Ninja, a C++20 compiler and JUCE's Linux build dependencies. On Debian these include the ALSA, JACK, FreeType, fontconfig, OpenGL, X11, Xext, Xinerama, Xrandr, Xcursor, Xrender and Xcomposite development packages. CMake downloads a pinned, hash-checked JUCE 8.0.15 archive. To use a local checkout, configure with `-DFETCHCONTENT_SOURCE_DIR_JUCE=/absolute/path/to/JUCE`.

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=4
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target Fauna_Standalone Fauna_VST3 voicetest check_source check_mechanics inspect_voice
```

The standalone is in `build-release/Fauna_artefacts/Release/Standalone/Fauna`. The plug-in is the entire `build-release/Fauna_artefacts/Release/VST3/Fauna.vst3` directory. Fauna versions share a class ID. Keep earlier bundles outside the host scan path. This project does not load old Super Synth states.

## Development

See [CONTEXT.md](CONTEXT.md) for architecture, test commands, handoff notes and known limitations. The initial build was verified on Linux. Other targets are unverified.

## Credits

The field-guide illustrations were generated for Fauna. The editor uses [XCharter](vendor/xcharter/NOTICE.txt) by Michael Sharpe, based on Bitstream Charter. See [wildlife photographs](docs/Photography.md), [field references](docs/Field-Sources.md), [CMUdict](vendor/cmudict/README.md) and [JUCE licensing](https://github.com/juce-framework/JUCE/blob/91ad83ae34a81e0833b1a2b0866f54846370ae53/LICENSE.md). Attribution and license terms for each resource remain with its respective contributor. Research notes cover the [vocal sources](docs/Fauna-Research.md), [sustained voice](docs/Singing-Research.md) and [animal anatomy](docs/Animal-Anatomy.md).
