# Fauna 3.1

**Umwelt Technologies** · Standalone · VST3 · Audio Unit for Mac · C++20 / JUCE

Build an animal, press a key and hear the parts move together. A cricket can play through its wing alone. A whale can sing through two sacs while a second organ vibrates a plate. Add words if you want to teach the animal a phrase.

Fauna generates all its sound while you play. The instrument uses no recorded calls, speech samples, impulse responses or sampled notes.

[Download Fauna 3.1.0](https://github.com/umwelt-tech/Fauna/releases/tag/v3.1.0) · [Hear nine Oddities](https://github.com/umwelt-tech/Fauna/releases/download/v3.1.0/Oddities.flac) · [Watch the anatomy move](https://github.com/umwelt-tech/Fauna/releases/download/v3.1.0/Cutaway.mp4)

## Start playing

Extract the package for your system. Each includes the 80 factory sounds and editable copies of the patches.

| System | Standalone | Plug-in |
| --- | --- | --- |
| Windows x64 | Run `Fauna.exe`. | Copy the complete `Fauna.vst3` folder to your host's VST3 directory, typically `C:\Program Files\Common Files\VST3`. |
| macOS 13+ on Intel or Apple silicon | Copy `Fauna.app` to Applications. | Put `Fauna.vst3` in `~/Library/Audio/Plug-Ins/VST3` or `Fauna.component` in `~/Library/Audio/Plug-Ins/Components`. |
| Linux x86-64 | Run `./Fauna`, or `./run.sh` in the source checkout. | Copy the complete `Fauna.vst3` folder to `~/.vst3`. |

The Windows binaries are unsigned. The Mac bundles have ad hoc signatures and no Apple notarization. Your system may display a warning or block the first launch. For plug-ins, rescan and create an instrument track in your host.

The standalone's **Settings** page opens the audio and MIDI device chooser. Use a MIDI keyboard, play the aged keys below the anatomy, or press **Audition** for a repeating phrase. **Stop** silences all voices.

Choose **001 Dawn Thrush**. Hold D4 as the two sides of the syrinx move. Select **I** to see the tube carrying the sound, then **II** for the mouth. Drag **Size** on the drawing and listen to the held note. If an earlier session opens, save any changes before loading the new bank.

![Dawn Thrush with the construction diagram and a rotating view of the syrinx](docs/Instrument.png)

## Build a creature

Start with **021 Meadow Cricket**. Its file and scraper excite a wing plate. The plate radiates directly to **Out**. No mouth or word is involved.

1. In **Construction**, select **B**, then choose **Phonic lips** from the illustrated row. The new organ joins the same path as A. Hold a key and drag **Detune B** or **Strength B** on the model.
2. Select **II** and fit an **Air sac**. The new chamber intercepts the plate's output. Drag between **I** and **Out** to let some of the plate radiate directly as well. Repeat the drag to remove that connection.
3. Drag between **B** and **I** to disconnect the lips from the wing. Join **B** to **II**. Now the cricket and the lips meet only in the air sac.
4. Select **III** and add a **Mouth** if you want to shape the call with teeth, tongue and lips. **Save** writes the structure, settings and optional words to an editable `.fauna` file.

**Try the finished [Reef Cricket patch](examples/Reef%20Cricket.fauna).** Its phonic lips sound an octave below the wing. The phrase “Follow the moon” is saved with the patch and detached. Hold D4, then choose **Words → Attach** and play D4 again.

Any earlier part can feed a later body. Branch, reconnect and repeat parts freely within two source positions (A, B) and four body positions (I–IV). Outputs can come from any combination of these six. **Off** silences a source. **Bypass** passes its inputs through. A part with no path from a source to **Out** is disconnected. Disconnect every path for silence. The diagram allows no feedback loops between parts.

Click the portrait to fit a new species' starting anatomy. **Species anatomy** restores the present portrait's organs, wiring, beak and teeth. Both keep your applied words. To change only the profile and keep a custom structure, use the **Voice** selector on **Advanced**. Use **Open** to load a saved construction.

![Selecting and connecting a membrane on the construction bench](docs/Construction.png)

### Choose a source

| Organ | What sets the sound in motion | Example |
| --- | --- | --- |
| Larynx | Air drives the inner and outer layers of a pair of folds into vibration. | 009 Ridge Howl |
| Syrinx | Two margins vibrate under shared pressure with adjustable coupling. | 001 Dawn Thrush |
| Baleen fold | A mobile pad opposes a fold. Recirculated flow changes the pressure across it. | 017 Long Descent |
| Phonic lips | A nasal chamber stores pressure and releases it between two lips. Raise Pulse to push a whistle towards clicks. | 019 Reef Whistle |
| File & scraper | A moving scraper strikes teeth. The wing rings between impacts. | 021 Meadow Cricket |
| Tymbal | Ribs buckle under load and spring back as the muscle relaxes. | 023 Bronze Cicada |
| Wings | Drives at two wing roots flex the trailing edge against air resistance. | 024 Clover Bee |

For any source, drag **Size**, **Tension** and **Pulse**. The response depends on the mechanism. For example, Size changes the number of tymbal ribs. Pulse changes the rate of a cricket's strokes. Source B has its own interval and strength. Both sources belong to one creature and can feed the same resonator.

### Shape the output

The choices are **Tube**, **Air sac**, **Shell**, **Wing plate**, **Melon**, **Mouth** and **Membrane**. Change **Size** and **Damping** on each one. Try **031 Sea Lantern**. A baleen fold feeds two air sacs of different sizes, wings shake a plate, and all three branches meet at a membrane. Select **IV**, play a low chord and change its damping. Disconnect **I** from **Out** to hear the membrane on its own.

![Sea Lantern with three paths meeting at the membrane](docs/SeaLantern.png)

## Add an optional phrase

1. Load **013 Open Throat**. Play a key first. Every factory program starts with an empty score.
2. Switch from **Construction** to **Words**, type **Follow the moon** and press Enter or **Apply**. Select **Airway**, hold A3 for several seconds, then release for the final consonant.
3. **Detach** keeps the phrase in the patch and lets the animal play freely again. **Attach** restores it. Clear the text and press **Apply** to remove it. Changes start on the next key. Switching tabs alone leaves the sound alone.
4. Try `/ m uw n` for “moon”. Drag through the score to preview the movement silently. **Pace** adjusts timing and **Diction** changes the force of articulation. The four curves show commands. **Live** shows the response of the foreground note.

English uses a local dictionary. A leading slash accepts space-separated [phonemes](docs/Phonemes.md) in either case. Use `_` for a rest. A phrase holds up to 240 UTF-8 bytes and 128 sounds. Invalid input leaves the applied phrase intact. Escape in the text field restores the applied line.

The [word compiler](docs/Articulation.md) translates the phrase into timed forces, bends and muscle commands. The instrument receives those commands without letters, phoneme names or vowel targets. A body without a mouth still responds to changing tension, constriction, rhythm and load. For speech articulation, connect a Mouth and give it a route to Out. Intelligibility depends on the anatomy, pitch and timing.

![A wolf articulating the held part of moon](docs/Moon.png)

## Find a sound

Open **Presets** or click the current name. Search by animal, organ, resonator, number, family or description. Try *tymbal* or *melon*. Combine tags to require all of them, such as **Warm** and **Swell**. Click a column heading to sort and click again to reverse. Select a row to load it. Double-click to recall it and return. Escape returns with the current selection.

The [80 patches](presets) cover all 41 profiles. **Wildlife** spans 001–024. Try the insect group at 021–024 or compare the two whale mechanisms at 017 and 019. **Chimeras** spans 025–048. Hold a quiet high note with **025 Amberwing** for the bat and wing scraper. Try **040 Dune Singer** for a toothed bill, or **045 Silk Choir** for a wing hum above a vowel.

**Oddities** spans 049–080. These 32 imaginary creatures fall into eight families. **Hybrid** finds any patch with two active organs.

| Sound | Playing idea |
| --- | --- |
| 049 Quartz Wren | Roll a high minor chord downwards. A whistle and a buckling tymbal ring through a shell. |
| 053 Watch Beetle | Hold D4. The two scrapers play three strokes against two. |
| 057 Cellar Dragon | Try short, syncopated bass notes. The wings move an octave below the throat. |
| 064 Salt Cathedral | Apply “Follow the moon” to a long note. Two separate mouths feed a membrane. |
| 066 Kelp Harp | Play a rising broken chord. The scraper gives each whistle a sharp leading edge. |
| 070 Rubber Duck | Jump from a low note to two high, short replies. |
| 075 Bog Light | Let a bare fourth ring and follow the drifting high partial. |
| 080 Last Eclipse | Hold a low D and A, then add the F above them. Give the return sac time to fill. |

![Oddities in the full preset browser](docs/Oddities.png)

## Play and edit

Drag a point or its label, hold Shift for precision and double-click to reset. In **Parts**, **Airway**, **Tissue** and **Mouth**, drag the background to orbit, scroll to zoom, Shift-drag to pan and double-click the background to reset the camera. **Enlarge** gives the model more room. Rapid vibrations are shown through magnified motion and contact.

- **Parts** shows the highlighted organ or chamber. Use **Construction** to change the selection.
- **Airway** and **Mouth** edit the passages, teeth, beak, nasal port and side branches. A disconnected mouth appears as a preview.
- **Tissue** sets elasticity, friction, coupling and texture. **Fold interval** changes the pitch relationship between the vibrating margins. **Motion** controls pitch, drift and the evolving phrase.
- Drag the **Pressure envelope** to set attack, decay, sustain, release and output. Set sustain to zero to let a note die away under your finger.

![Fold interval and twin folds in the Tissue view](docs/Tissue.png)

**Advanced** exposes all 63 parameters together. Click a value to type it. The input and output buttons use the same connections as Construction. To enter a mask, add A = 1, B = 2, I = 4, II = 8, III = 16 and IV = 32 for the desired inputs. For example, 9 connects A and II.

![Advanced editing with the two sources and all four body stages](docs/Advanced.png)

Pitch bend spans two semitones either way. CC1 adds vibrato, CC11 sets expression, CC64 holds notes and channel pressure increases effort. Each played note takes one of the 16 voice slots, including sounds with two organs.

## Model and compatibility

These are reduced mechanical models. The [organ notes](docs/Animal-Anatomy.md) describe their physical assumptions. Moving tissue, contact, air and vibrating structures generate the excitation. Travelling waves and resonant modes carry it through the connected parts. The shapes and timings are designed for a playable pitch range. Fauna does not predict the recorded sound of a particular animal or simulate every muscle in three dimensions. Fauna builds the illustrative meshes on the CPU. JUCE composites the page with the chosen renderer.

**Upgrading from 3.0** · Duet, Partner, Borrow and Width have been removed. Old patches retain their main anatomy and optional words. The partner voice and its automation no longer play. The ten former Duet presets were redesigned for one creature. The first 48 program numbers stay in place. Back up old sessions and keep your earlier version for exact recall.

The state format remains `umwelt.fauna.3`. The [3.0 bank](archive/presets-v3.0) is archived. [2.1](archive/presets-v2.1), [2.0](archive/presets-v2.0) and [v1](archive/presets-v1) files can be imported. They start with a single source and a mouth, and retain their previous text or translated vowel. Program numbers have new meanings. Keep earlier binaries and original projects for exact playback of old sounds and automation.

## Settings and build details

Open **Settings** to try changes on the piano. The standalone and plug-in remember their own choices on this computer. Loading a preset leaves these preferences alone.

- **Renderer** defaults to OpenGL. Fauna uses software drawing if OpenGL is unavailable or fails to start. You can also select Software directly. Your choice is saved immediately. The graphics driver determines whether OpenGL uses hardware acceleration.
- **Animation refresh rate** sets how often the moving diagrams update. Choose 12, 24 or 48 Hz. Audio processing runs independently.
- **Computer keyboard** sets the note played by A. The piano shows the rest of the mapping. Choose Off to stop typing keys from playing notes. Some hosts reserve letter keys for shortcuts.
- **Key velocity** follows click position or uses a fixed level for both clicks and typing. Your MIDI keyboard keeps its own velocity response.
- **Audio & MIDI** shows the sample rate and block size. The standalone opens the device chooser here. In a DAW, configure devices in the host.

Click the **logo beside Fauna** or the Umwelt Technologies logo in Settings to see the version, build time, format, system, renderer and audio details. **Copy details** puts that information on your clipboard. Press Escape or click **Back** to return.

![Editor settings with a computer keyboard map](docs/Settings.png)

## Linux build and launch

In the extracted Linux binary package, run `./Fauna`. In a source checkout, run `./run.sh` from this folder. It builds on first launch if the standalone is missing. The app starts with audio enabled. The standalone fits its controls and keyboard inside the window, including tiled layouts.

Fauna keeps device and session settings in `~/.config/umwelt-tech/Fauna-2.settings`. Separate files named `Fauna-2-desktop.settings` and `Fauna-2-plugin.settings` hold editor preferences. If a saved OpenGL choice causes display trouble, launch with `FAUNA_RENDERER=software ./run.sh`, then click **Software** in Settings. For a plug-in, start the host with the same environment variable. Unset it for normal use. `FAUNA_RENDERER=opengl` also overrides the saved choice at launch. When the display lacks a compatible GLX visual, Fauna uses software drawing.

A source build requires CMake 3.22 or newer, Ninja, a C++20 compiler and JUCE's Linux build dependencies. On Debian these include the ALSA, JACK, FreeType, fontconfig, OpenGL, X11, Xext, Xinerama, Xrandr, Xcursor, Xrender and Xcomposite development packages. CMake downloads a pinned, hash-checked JUCE 8.0.15 archive. To use a local checkout, configure with `-DFETCHCONTENT_SOURCE_DIR_JUCE=/absolute/path/to/JUCE`.

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=2
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target Fauna_Standalone Fauna_VST3 voicetest check_source check_mechanics check_exciter inspect_voice
```

The standalone is in `build-release/Fauna_artefacts/Release/Standalone/Fauna`. The plug-in is the entire `build-release/Fauna_artefacts/Release/VST3/Fauna.vst3` directory. Fauna versions share a class ID. Keep earlier bundles outside the host scan path. This project does not load old Super Synth states.

## Development

See [CONTEXT.md](CONTEXT.md) for architecture, test commands, handoff notes and known limitations. [Native build jobs](.github/workflows/release.yml) include offline rendering and state recall. The [Windows test host](tools/windows/README.md) also exercises the plug-in through the VST3 interface.

## Credits

The field-guide illustrations were generated for Fauna. The editor uses [XCharter](vendor/xcharter/NOTICE.txt) by Michael Sharpe, based on Bitstream Charter. See [wildlife photographs](docs/Photography.md), [field references](docs/Field-Sources.md), [CMUdict](vendor/cmudict/README.md) and [JUCE licensing](https://github.com/juce-framework/JUCE/blob/91ad83ae34a81e0833b1a2b0866f54846370ae53/LICENSE.md). Attribution and license terms for each resource remain with its respective contributor. Research notes cover the [vocal sources](docs/Fauna-Research.md), [sustained voice](docs/Singing-Research.md) and [animal anatomy](docs/Animal-Anatomy.md).
