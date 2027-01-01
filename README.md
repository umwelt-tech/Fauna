# Fauna

**Umwelt Technologies** · Standalone instrument and VST3 · C++20 / JUCE

Fauna plays animal calls, sustained melodies and sung or spoken words. Human is one of 41 voice profiles. A note uses the same vocal source, biomechanical model and articulating tract regardless of the profile you choose.

![Timber Wolf singing Follow the moon with the moving tract and current phoneme visible](docs/Wolf.png)

## Try a phrase

Start with **083 · Timber Wolf — Follow the moon**. Click **Audition** or hold A3. The highlighted phoneme follows the voice. Drag Tongue, Jaw or Pressure on the diagram and listen for the change. Drag the background to change the viewing angle.

Choose **Human**, **Raven** or **Humpback** beneath the portrait. This changes the profile and keeps the words, pitch and patch settings in place. Selecting a library row recalls a complete preset. Double-click that row to discard edits and hear the factory version again.

| Delivery | What a key does |
| --- | --- |
| Call | Plays a repeating gesture. C4 uses its home pitch and other notes transpose it. |
| Sing | Sustains the note with drift, vibrato, pressure and breath. The vowel selector switches to Sing. |
| Lyrics | Sings the phrase repeatedly at the held pitch. |
| Steps | Advances one syllable per key press. Hold the vowel and release for its final consonants. Restart returns to the beginning on the next press. |
| Speak | Reads the phrase once, with stress and inflection around the played note. |

Enter a short English lyric and press **Enter** or **Apply**. Play the next note to hear it. An unfamiliar word can be written with phonemes by starting the whole line with a slash, for example `/ f aa l ou _ dh ax _ m uw n`. Use lower-case codes from [the phoneme table](docs/Phonemes.md) and an underscore for a rest. The maximum is 240 UTF-8 bytes and 128 phonemes. The dictionary runs locally.

## How Fauna sings words

Try `/ m uw n` for “moon”. Watch the lips close for **m**, open for **oo**, then watch the tongue close near the front for **n**. The chosen voice excites a moving model of the mouth and nasal passage. Fauna computes those resonances live. A pronunciation score sets the gestures. The source blends synthesized excitation with adjustable tissue and airway simulation. Hisses and short consonant bursts use shaped noise. No recorded words are played.

## Shape the voice

- **Anatomy** changes the body mix, tissue contribution, fold tension, closure, tract, mouth and nasal opening. Shift-drag to fine-tune. Double-click to reset a control.
- **Expression** sets pressure, breath, onset, release, irregular motion and vibrato. MIDI pitch bend spans two semitones each way. CC1 adds vibrato, CC11 controls expression, CC64 holds notes and channel pressure increases effort.
- **Character** controls pronunciation, colour, field imprint, pitch tracking, friction and resonance. Imprint uses a spectral analysis for each wildlife profile. Human has no field recording.
- **Duet** chooses a partner. Borrow transfers gesture. Raise Duet to hear a second instance of the same model on the next note. Sixteen voice slots allow eight two-part notes.

![Human in Steps mode with a second singer](docs/Human.png)

## The new bank

All 328 programs are embedded. Search by number, animal, family, title or lyric. The [individual presets](presets) are also available for editing. **Save** writes human-readable JSON with the extension `.fauna`. **Open** validates the complete patch before replacing the current sound.

| Programs | Collection | Try |
| --- | --- | --- |
| 001–041 | Wild | 026 Crowned Sparrow |
| 042–082 | Solo | 064 Raven |
| 083–123 | Verse | 123 Human |
| 124–164 | Duets | 124 Timber Wolf + Great Horned Owl |
| 165–205 | Nocturne | 175 Humpback |
| 206–246 | Chimera | 228 Raven |
| 247–287 | Whispers | 252 House Cat |
| 288–328 | Steps | 288 Timber Wolf |

These are musical models. Some profiles represent different calls of the same species. The diagram is schematic. Sensor readouts are simulated quantities. Singing English through animal, insect and bird sources is an artistic experiment. Pronunciation varies with pitch and profile.

## Linux build and launch

In the extracted Linux binary package, run `./Fauna`. In a source checkout, run `./run.sh` from this folder. It builds on first launch if the standalone is missing. The app starts with audio enabled. Use **Options** to select the device and MIDI keyboard. The preferences file is `~/.config/umwelt-tech/Fauna.settings`. Use `FAUNA_RENDERER=software ./run.sh` for a software-rendered window.

A source build requires CMake 3.22 or newer, Ninja, a C++20 compiler and JUCE's Linux build dependencies. On Debian these include the ALSA, JACK, FreeType, fontconfig, OpenGL, X11, Xext, Xinerama, Xrandr, Xcursor, Xrender and Xcomposite development packages. CMake downloads a pinned, hash-checked JUCE 8.0.15 archive. To use a local checkout, configure with `-DFETCHCONTENT_SOURCE_DIR_JUCE=/absolute/path/to/JUCE`.

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=4
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target Fauna_Standalone Fauna_VST3 voicetest inspect_voice
```

The standalone is in `build-release/Fauna_artefacts/Release/Standalone/Fauna`. The plug-in is the entire `build-release/Fauna_artefacts/Release/VST3/Fauna.vst3` directory. It has its own class ID. Keep a separate folder for any earlier bundle with the same filename. This project does not load old Super Synth states.

## Development

See [CONTEXT.md](CONTEXT.md) for architecture, test commands, handoff notes and known limitations. The initial build was verified on Linux. Other targets are unverified.

## Credits

See [wildlife photographs](docs/Photography.md), [field references](docs/Field-Sources.md), [CMUdict](vendor/cmudict/README.md) and [JUCE licensing](https://github.com/juce-framework/JUCE/blob/91ad83ae34a81e0833b1a2b0866f54846370ae53/LICENSE.md). Attribution and license terms for each resource remain with its respective contributor. Research notes cover the [vocal sources](docs/Fauna-Research.md), [sustained voice](docs/Singing-Research.md) and [animal anatomy](docs/Animal-Anatomy.md).
