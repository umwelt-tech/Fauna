#include "Ensemble.h"
#include <initializer_list>
#include <stdexcept>
#include <string_view>

namespace fauna
{
namespace
{
using O = Organ;
using C = Chamber;
struct Driver
{
    Organ kind;
    float size, tension, pulse;
};
struct Pair
{
    Driver a;
    Driver b{O::Off, .5f, .5f, .5f};
    float interval = 0, mix = .5f;
};
// Input and outlet masks use the same order as the patching diagram.
// Stages can split a signal, combine branches, and radiate at several points.
constexpr int A = 1, B = 2, I = 4, II = 8, III = 16, IV = 32;
struct Section
{
    Chamber kind;
    int input;
    float size, damping;
};
struct Envelope
{
    float attack, decay, sustain, release;
};
struct Performance
{
    float pace, motion, contour, focus, drift, vibrato, rate;
};
using Adjustment = std::pair<Parameter, float>;
constexpr auto trim = std::to_array<float>({
#include "Levels.inc"
});
static_assert(std::size(trim) == total);

int profile(std::string_view name)
{
    for (int i = 0; i < helio::fauna::count; ++i)
        if (name == helio::fauna::animal(i).name)
            return i;
    throw std::logic_error("Unknown factory voice " + std::string(name));
}
} // namespace

const std::vector<Preset>& library()
{
    static const auto sounds = []
    {
        std::vector<Preset> all;
        all.reserve(total);
        int collection = 0;
        auto add = [&](const char* name, const char* voice, const char* family, const char* tags,
                       const char* description, Pair sources, std::initializer_list<Section> path,
                       int outlets, Envelope env, Performance song, std::initializer_list<Adjustment> edits)
        {
            auto p = defaults();
            const int animal = profile(voice);
            p[Species] = float(animal);
            naturalStructure(p, animal);
            auto driver = [&](int index, Driver d)
            {
                p[index] = static_cast<float>(d.kind);
                p[index + 1] = d.size;
                p[index + 2] = d.tension;
                p[index + 3] = d.pulse;
            };
            driver(SourceA, sources.a);
            driver(SourceB, sources.b);
            p[PitchB] = sources.interval;
            p[MixB] = sources.mix;
            if (path.size() > 4)
                throw std::logic_error("Too many chambers");
            int index = Stage1;
            for (auto stage : path)
            {
                p[index] = static_cast<float>(stage.kind);
                p[index + 1] = float(stage.input);
                p[index + 2] = stage.size;
                p[index + 3] = stage.damping;
                index += 4;
            }
            for (; index <= Stage4; index += 4)
            {
                p[index] = static_cast<float>(C::Bypass);
                p[index + 1] = 0;
                p[index + 2] = p[index + 3] = .5f;
            }
            p[Outlets] = float(outlets);
            p[Attack] = env.attack;
            p[Decay] = env.decay;
            p[Sustain] = env.sustain;
            p[Tail] = env.release;
            p[Pace] = song.pace;
            p[Feeling] = song.motion;
            p[Depth] = song.contour;
            p[Focus] = song.focus;
            p[Drift] = song.drift;
            p[Vibrato] = song.vibrato;
            p[Speed] = song.rate;
            p[SpeechMix] = .95f;
            p[Twin] = 0;
            p[Roughness] = .12f;
            p[Grit] = .21f;
            p[Nose] = .05f;
            p[Air] = .1f;
            for (const auto& [parameter, value] : edits)
                p[parameter] = value;

            p[Volume] = trim.at(all.size());
            // Every specimen speaks through its own anatomy from the first key.
            // A musician may add an independent articulation score afterwards.
            Preset preset{name, {}, p, {}, collection, family, tags, description};
            if (sources.b.kind != O::Off)
                preset.tags += " Hybrid";
            all.push_back(std::move(preset));
        };

        // Wildlife. The bird's beak is part of its outlet. Short, fine
        // passages favour the small singers, a long coiled one the crane.
        add("Dawn Thrush", "Hermit Thrush", "Songbirds", "Warm Clear Airy",
            "Ease into a high note. The paired lips of the syrinx flutter behind a short, open bill.",
            {{O::Syrinx, .34f, .63f, .43f}}, {{C::Tube, A, .31f, .42f}, {C::Mouth, I, .38f, .32f}}, II,
            {.041f, 1.36f, .83f, .48f}, {1.06f, .86f, .94f, .72f, 6, 14, 6.12f},
            {{Twin, .18f},
             {Interval, 0},
             {Effort, 1.09f},
             {Colour, .66f},
             {Stretch, .56f},
             {Body, .45f},
             {Air, .085f},
             {Gape, .62f},
             {Length, .82f},
             {Throat, .59f},
             {Resonance, .62f}});

        add("Two Warblers", "Yellow-rumped Warbler", "Songbirds", "Bright Trill",
            "Two edges of one syrinx quiver close to unison. Try a fast turn above a held note.",
            {{O::Syrinx, .23f, .73f, .89f}}, {{C::Tube, A, .2f, .39f}, {C::Mouth, I, .28f, .42f}}, II,
            {.019f, .63f, .74f, .21f}, {1.42f, .93f, 1.11f, .61f, 10, 17, 8.72f},
            {{Twin, .52f},
             {Interval, 0},
             {Colour, .79f},
             {Stretch, .65f},
             {Length, .65f},
             {Gape, .43f},
             {Material, .31f},
             {Air, .065f}});

        add("Birch Tip", "Chickadee", "Songbirds", "Clear Bright",
            "Leave a little space between paired notes. A narrow tube carries each whistle to the beak.",
            {{O::Syrinx, .18f, .74f, .26f}}, {{C::Tube, A, .26f, .28f}, {C::Mouth, I, .17f, .26f}}, II,
            {.013f, .78f, .64f, .17f}, {1.31f, .77f, .92f, .81f, 4, 8, 7.42f},
            {{Stretch, .72f}, {Colour, .73f}, {Closure, .56f}, {Length, .73f}, {Gape, .31f}, {Air, .042f}});

        add("Hollow Oak", "Great Horned Owl", "Forest birds", "Soft Deep",
            "A slow hoot swells inside the throat sac. Try a low pair of notes a fourth apart.",
            {{O::Syrinx, .82f, .27f, .18f}}, {{C::Sac, A, .79f, .68f}, {C::Mouth, I, .64f, .6f}}, II,
            {.144f, .91f, .76f, .51f}, {.92f, .93f, 1.11f, .68f, 9, 10, 3.41f},
            {{Colour, .22f},
             {Gape, .3f},
             {Material, .82f},
             {Body, .7f},
             {Closure, .37f},
             {Length, 1.19f},
             {Air, .19f}});

        add("Cross Lake", "Common Loon", "Water birds", "Clear Swell",
            "A throat sac hums beneath a rising wail. Overlap the notes of a slow middle-register melody.",
            {{O::Syrinx, .61f, .56f, .34f}},
            {{C::Tube, A, .69f, .36f}, {C::Sac, A, .61f, .35f}, {C::Mouth, I | II, .57f, .38f}}, II | III,
            {.178f, 1.85f, .86f, .69f}, {.89f, .97f, 1.15f, .61f, 8, 22, 4.53f},
            {{Colour, .46f}, {Body, .58f}, {Length, 1.18f}, {Gape, .48f}, {Beak, .97f}, {Air, .09f}});

        add("Dove at Dusk", "Mourning Dove", "Forest birds", "Soft Warm",
            "A loose syrinx feeds a soft throat sac. Let the coo subside before answering it.",
            {{O::Syrinx, .69f, .33f, .24f}}, {{C::Sac, A, .62f, .78f}, {C::Mouth, I, .65f, .71f}}, II,
            {.094f, .97f, .68f, .44f}, {1.12f, .72f, .93f, .79f, 5, 9, 4.3f},
            {{Colour, .29f}, {Closure, .31f}, {Material, .77f}, {Gape, .24f}, {Length, 1.03f}, {Air, .16f}});

        add("Crane Flight", "Sandhill Crane", "Water birds", "Grainy Trill",
            "A rolling bugle travels down a long windpipe. Lean into the second note of each pair.",
            {{O::Syrinx, .74f, .65f, .78f}},
            {{C::Tube, A, .89f, .38f}, {C::Tube, I, .83f, .34f}, {C::Mouth, II, .61f, .29f}}, III,
            {.06f, .92f, .79f, .31f}, {1.19f, .95f, 1.07f, .69f, 9, 22, 7.72f},
            {{Colour, .68f},
             {Closure, .72f},
             {Length, 1.27f},
             {Roughness, .35f},
             {Grit, .52f},
             {Gape, .67f},
             {Effort, 1.24f}});

        add("Raven Rattle", "Raven", "Corvids", "Dark Grainy",
            "The two sides of the syrinx rub against each other in pitch. Try short low calls.",
            {{O::Syrinx, .71f, .39f, .67f}}, {{C::Tube, A, .52f, .45f}, {C::Mouth, I, .71f, .4f}}, II,
            {.026f, .53f, .64f, .27f}, {.78f, .9f, 1.18f, .59f, 12, 13, 4.25f},
            {{Twin, .39f},
             {Interval, 7},
             {Grit, .67f},
             {Body, .72f},
             {Roughness, .53f},
             {Stretch, .39f},
             {Closure, .74f},
             {Length, 1.1f},
             {Gape, .75f}});

        // Land mammals. The changing oral aperture and pressure act on
        // the larynx. Each singer has its own drive and articulation.
        add("Ridge Howl", "Timber Wolf", "Mammals", "Warm Swell",
            "A narrow nose colours the open howl. Lean into a long low note, then answer it a fifth up.",
            {{O::Larynx, .68f, .51f, .4f}}, {{C::Mouth, A, .67f, .43f}}, I, {.22f, 2.28f, .91f, .72f},
            {.97f, .91f, 1.12f, .62f, 11, 21, 4.77f},
            {{Sac, .24f},
             {Membrane, .17f},
             {Body, .71f},
             {Colour, .44f},
             {Length, 1.19f},
             {Throat, .67f},
             {Air, .2f},
             {Gape, .58f},
             {Nose, .17f},
             {Grit, .29f}});

        add("Otter Ripple", "River Otter", "Mammals", "Pulsed Bright",
            "Close, quick chirps slip out through the teeth. Repeat one note with different velocities.",
            {{O::Larynx, .25f, .72f, .77f}}, {{C::Mouth, A, .34f, .35f}}, I, {.017f, .57f, .65f, .17f},
            {1.55f, .82f, 1.06f, .64f, 9, 17, 7.18f},
            {{Colour, .73f}, {Teeth, .71f}, {Gape, .45f}, {Length, .69f}, {Tongue, .76f}, {Grit, .38f}});

        add("Autumn Elk", "Bull Elk", "Mammals", "Clear Swell",
            "The whistle rides above a low bellow. Let the pressure rise through a long note.",
            {{O::Larynx, .8f, .69f, .31f}}, {{C::Tube, A, .84f, .43f}, {C::Mouth, I, .76f, .34f}}, II,
            {.128f, 1.69f, .86f, .55f}, {.99f, .96f, 1.19f, .59f, 10, 19, 5.27f},
            {{Twin, .31f},
             {Interval, 19},
             {Closure, .62f},
             {Stretch, .74f},
             {Throat, .77f},
             {Gape, .66f},
             {Effort, 1.31f},
             {Roughness, .27f},
             {Length, 1.26f}});

        add("Dust Bath", "Elephant", "Mammals", "Deep Grainy",
            "A broad throat opens onto a long trunk. Try a forceful call and a quiet answer an octave down.",
            {{O::Larynx, .94f, .29f, .45f}}, {{C::Mouth, A, .75f, .47f}, {C::Tube, I, .97f, .38f}}, II,
            {.073f, 1.23f, .8f, .41f}, {.78f, .89f, .98f, .7f, 8, 14, 3.74f},
            {{Nose, .74f},
             {Body, .8f},
             {Material, .79f},
             {Length, 1.44f},
             {Colour, .42f},
             {Closure, .64f},
             {Effort, 1.26f},
             {Grit, .58f},
             {Roughness, .3f}});

        add("Open Throat", "Human", "Mammals", "Warm Clear",
            "A single open voice. Try a quiet phrase first, then give this singer some words.",
            {{O::Larynx, .51f, .51f, .43f}}, {{C::Mouth, A, .5f, .4f}}, I, {.074f, 1.32f, .87f, .38f},
            {1.f, .81f, .92f, .74f, 7, 18, 5.16f},
            {{Colour, .49f},
             {Body, .56f},
             {Gape, .61f},
             {Throat, .58f},
             {Nose, .13f},
             {Teeth, .55f},
             {Air, .13f},
             {Grit, .31f},
             {SpeechMix, 1.f}});

        // Expandable sacs, a vibrating throat and the waterline.
        add("Rush Chorus", "Green Treefrog", "Amphibians", "Bright Pulsed",
            "Two cheek sacs load a single throat. Repeat one short note, then let it ring.",
            {{O::Larynx, .24f, .72f, .86f}},
            {{C::Sac, A, .31f, .35f}, {C::Sac, A, .47f, .25f}, {C::Membrane, I | II, .32f, .38f}}, I | III,
            {.034f, .68f, .67f, .18f}, {1.39f, .89f, 1.17f, .69f, 9, 18, 8.81f},
            {{Colour, .76f}, {Body, .33f}, {Grit, .39f}, {Roughness, .3f}, {Effort, 1.19f}});

        add("Mud Bank", "Bullfrog", "Amphibians", "Deep Pulsed",
            "A large resonant sac carries a broad, low call. Play the same pitch in short and long bursts.",
            {{O::Larynx, .86f, .23f, .48f}}, {{C::Sac, A, .92f, .29f}, {C::Membrane, I, .71f, .52f}}, II,
            {.068f, 1.22f, .74f, .29f}, {.91f, .98f, 1.13f, .62f, 10, 9, 3.26f},
            {{Colour, .3f},
             {Body, .87f},
             {Closure, .63f},
             {Material, .71f},
             {Roughness, .39f},
             {Effort, 1.28f}});

        add("Still Water", "Alligator", "Reptiles", "Dark Deep",
            "A low bellow sets the throat wall trembling. Hold a bass note under a short answer.",
            {{O::Larynx, .95f, .21f, .29f}}, {{C::Membrane, A, .88f, .54f}, {C::Mouth, A | I, .85f, .59f}},
            II, {.186f, 2.39f, .87f, .63f}, {.71f, .98f, 1.15f, .68f, 13, 9, 3.01f},
            {{Body, .91f},
             {Grit, .56f},
             {Effort, 1.3f},
             {Gape, .41f},
             {Teeth, .89f},
             {Colour, .27f},
             {Length, 1.34f},
             {Roughness, .47f},
             {Closure, .68f}});

        // Baleen and toothed whales have different drives and acoustic paths.
        add("Long Descent", "Humpback Song", "Cetaceans", "Deep Swell",
            "The whale recirculates air past a pair of soft surfaces. Let a low note roll for several "
            "seconds.",
            {{O::Baleen, .88f, .34f, .22f}}, {{C::Sac, A, .94f, .41f}, {C::Tube, I, .84f, .63f}}, I | II,
            {.31f, 2.56f, .92f, 1.21f}, {.73f, .97f, 1.11f, .59f, 12, 19, 3.48f},
            {{Air, .14f}, {Colour, .35f}, {Body, .79f}, {Effort, 1.16f}, {Resonance, .69f}});

        add("Pod Call", "Orca", "Cetaceans", "Clear Trill",
            "Two sets of phonic lips sing through a shared melon. The higher voice breaks into a pulse.",
            {{O::Nasal, .57f, .58f, .33f}, {O::Nasal, .36f, .77f, .72f}, 12, .32f},
            {{C::Sac, B, .33f, .52f}, {C::Melon, A | I, .58f, .44f}}, II, {.051f, 1.52f, .84f, .42f},
            {1.08f, .93f, 1.1f, .63f, 8, 18, 6.85f},
            {{Colour, .62f}, {Stretch, .57f}, {Air, .07f}, {Resonance, .62f}});

        add("Reef Whistle", "Bottlenose", "Cetaceans", "Airy Clear",
            "A continuous dolphin whistle travels through the melon. Raise Pulse to break it into clicks.",
            {{O::Nasal, .39f, .72f, .12f}}, {{C::Melon, A, .43f, .35f}}, I, {.035f, .93f, .82f, .32f},
            {1.25f, .93f, .97f, .66f, 8, 16, 6.76f},
            {{Colour, .72f}, {Air, .12f}, {Roughness, .07f}, {Material, .44f}});

        add("Echo Train", "Porpoise", "Cetaceans", "Bright Pulsed",
            "Short snaps pass from the phonic lips to the melon. Try a high note over a low, steady pulse.",
            {{O::Nasal, .27f, .8f, .93f}}, {{C::Sac, A, .26f, .52f}, {C::Melon, A | I, .27f, .31f}}, II,
            {.009f, .79f, .68f, .14f}, {1.14f, .84f, 1.12f, .74f, 6, 7, 7.33f},
            {{Colour, .78f}, {Air, .045f}, {Effort, 1.17f}, {Body, .36f}});

        // Insects radiate directly from the moving plates and body cavities.
        add("Meadow Cricket", "Field Cricket", "Insects", "Trill Clear",
            "A file scrapes across the wing. Let one high note ring through several strokes.",
            {{O::File, .31f, .74f, .59f}}, {{C::Plate, A, .31f, .27f}}, I, {.016f, .83f, .78f, .15f},
            {1.07f, .82f, 1.05f, .77f, 6, 8, 7.46f},
            {{Grit, .47f}, {Colour, .65f}, {Body, .43f}, {Roughness, .18f}});

        add("Grass Rasp", "Grasshopper", "Insects", "Grainy Pulsed",
            "The leg file drives a broad wing plate and a hollow body. Repeat low notes for a coarse rattle.",
            {{O::File, .66f, .43f, .36f}}, {{C::Plate, A, .58f, .58f}, {C::Shell, I, .62f, .48f}}, I | II,
            {.011f, .43f, .58f, .11f}, {.93f, .86f, 1.13f, .69f, 9, 5, 6.9f},
            {{Grit, .71f}, {Roughness, .44f}, {Colour, .49f}, {Effort, 1.19f}});

        add("Bronze Cicada", "Cicada", "Insects", "Grainy Trill",
            "A ribbed tymbal buckles into the hollow abdomen. Change the size of the shell during a long "
            "note.",
            {{O::Tymbal, .52f, .67f, .83f}}, {{C::Shell, A, .49f, .26f}, {C::Sac, I, .37f, .55f}}, I | II,
            {.089f, 1.7f, .88f, .31f}, {.89f, .94f, 1.07f, .72f, 7, 11, 5.79f},
            {{Colour, .68f}, {Body, .61f}, {Grit, .54f}, {Roughness, .29f}, {Resonance, .7f}});

        add("Clover Bee", "Bumblebee", "Insects", "Warm Swell",
            "The wings and thorax vibrate together. Let a low third swell, then lift the two keys "
            "separately.",
            {{O::Wing, .56f, .49f, .41f}}, {{C::Shell, A, .46f, .61f}, {C::Plate, A, .59f, .71f}}, A | I | II,
            {.162f, 1.48f, .82f, .39f}, {.83f, .95f, 1.1f, .64f, 12, 15, 4.76f},
            {{Colour, .43f}, {Body, .56f}, {Roughness, .26f}, {Air, .16f}});

        // Chimeras. The two organs share one animal's breathing and motion.
        // Separate paths can radiate on their own or meet in a common cavity.
        collection = 1;
        add("Amberwing", "Spotted Bat", "Winged", "Airy Trill",
            "A bat sings through its throat and scrapes a file on each wing. Hold a high, quiet note.",
            {{O::Larynx, .34f, .66f, .39f}, {O::File, .3f, .79f, .68f}, 12, .29f},
            {{C::Mouth, A, .37f, .43f}, {C::Plate, B, .24f, .37f}, {C::Membrane, I | II, .32f, .42f}},
            I | III, {.065f, 1.41f, .78f, .48f}, {.85f, .93f, .95f, .71f, 7, 17, 6.6f},
            {{Length, .81f}, {Air, .18f}, {Gape, .44f}, {Teeth, .77f}, {Grit, .34f}, {Colour, .66f}});

        add("Honey Sparrow", "Crowned Sparrow", "Winged", "Warm Swell",
            "The wings hum an octave beneath the bird. Raise their strength as a long whistle opens.",
            {{O::Syrinx, .32f, .68f, .55f}, {O::Wing, .67f, .48f, .33f}, -12, .45f},
            {{C::Tube, A, .35f, .32f}, {C::Plate, B, .64f, .61f}, {C::Mouth, I, .42f, .38f}}, II | III,
            {.102f, 1.36f, .9f, .58f}, {1.04f, .89f, 1.13f, .72f, 7, 13, 6.91f},
            {{Colour, .56f}, {Closure, .41f}, {Length, .87f}, {Gape, .55f}, {Material, .48f}, {Air, .095f}});

        add("Copper Crow", "American Crow", "Winged", "Grainy Pulsed",
            "A buckling breastplate feeds a hollow bill. Add pressure for a sharper metallic cry.",
            {{O::Tymbal, .56f, .61f, .56f}, {O::Syrinx, .62f, .56f, .38f}, .1f, .7f},
            {{C::Shell, A, .52f, .31f}, {C::Tube, B, .7f, .4f}, {C::Mouth, I | II, .61f, .38f}}, III,
            {.024f, .71f, .68f, .32f}, {1.16f, .92f, 1.08f, .65f, 9, 16, 5.82f},
            {{Grit, .58f}, {Colour, .58f}, {Roughness, .32f}, {Teeth, .52f}, {Beak, .77f}, {Gape, .72f}});

        add("Tide Skater", "Killdeer", "Winged", "Clear Pulsed",
            "A coastal bird whistles through phonic lips. Its scraping wing answers just above the call.",
            {{O::Nasal, .36f, .73f, .25f}, {O::File, .21f, .76f, .41f}, 7, .34f},
            {{C::Melon, A, .4f, .41f}, {C::Plate, B, .22f, .39f}, {C::Shell, II, .28f, .47f}}, I | III,
            {.017f, .67f, .7f, .29f}, {1.47f, .9f, 1.09f, .73f, 8, 13, 8.31f},
            {{Colour, .74f}, {Roughness, .19f}, {Effort, 1.12f}, {Resonance, .64f}});

        add("Veil Moth", "Poorwill", "Winged", "Soft Trill",
            "Fine ribs flex beneath two broad wings. Play a slow broken chord and let the tremors drift.",
            {{O::Wing, .76f, .36f, .25f}, {O::Tymbal, .29f, .54f, .69f}, 12.1f, .25f},
            {{C::Plate, A, .74f, .71f}, {C::Shell, B, .46f, .63f}, {C::Membrane, I | II, .69f, .68f}},
            I | III, {.24f, 2.01f, .83f, .92f}, {.59f, .86f, 1.14f, .76f, 11, 12, 4.36f},
            {{Colour, .34f}, {Air, .21f}, {Roughness, .15f}, {Material, .86f}, {Body, .71f}});

        add("Cloud Cuckoo", "Common Cuckoo", "Winged", "Warm Clear",
            "A second set of folds recycles air below the syrinx. Play the two halves of a descending third.",
            {{O::Syrinx, .48f, .55f, .29f}, {O::Baleen, .78f, .38f, .31f}, -12, .42f},
            {{C::Tube, A, .39f, .41f}, {C::Sac, B, .71f, .56f}, {C::Mouth, I | II, .57f, .47f}}, I | III,
            {.064f, 1.13f, .71f, .37f}, {1.14f, .81f, 1.06f, .79f, 6, 9, 4.57f},
            {{Gape, .41f}, {Beak, .64f}, {Length, .98f}, {Body, .56f}, {Colour, .44f}});

        add("Sea Lantern", "Humpback", "Pelagic", "Deep Swell",
            "Slow wing strokes colour a whale call. Two soft sacs of different sizes share its pressure.",
            {{O::Baleen, .86f, .41f, .21f}, {O::Wing, .87f, .32f, .22f}, .1f, .29f},
            {{C::Sac, A, .91f, .52f},
             {C::Sac, A, .54f, .36f},
             {C::Plate, B, .78f, .46f},
             {C::Membrane, I | II | III, .82f, .44f}},
            I | IV, {.29f, 2.52f, .94f, 1.12f}, {.63f, .95f, 1.16f, .62f, 11, 23, 3.16f},
            {{Colour, .33f}, {Body, .81f}, {Air, .17f}, {Resonance, .76f}, {Effort, 1.14f}});

        add("Laughing Ray", "Tremolo Loon", "Pelagic", "Bright Trill",
            "A ray whistles through a syrinx into a melon. A phonic lip fires against the same cavity.",
            {{O::Syrinx, .5f, .66f, .74f}, {O::Nasal, .27f, .74f, .83f}, 12, .27f},
            {{C::Tube, A, .48f, .31f}, {C::Melon, I | B, .56f, .43f}}, II, {.03f, .92f, .73f, .29f},
            {1.27f, .98f, 1.1f, .6f, 10, 19, 8.71f},
            {{Colour, .73f}, {Body, .52f}, {Closure, .53f}, {Grit, .4f}});

        add("Hull Diver", "Canada Goose", "Pelagic", "Dark Grainy",
            "A scraper runs along the back of a large sea bird. The ribs and throat share a long tube.",
            {{O::Baleen, .81f, .42f, .35f}, {O::File, .77f, .37f, .37f}, 7, .26f},
            {{C::Sac, A, .88f, .43f}, {C::Shell, B, .79f, .28f}, {C::Tube, I | II, .94f, .59f}}, I | III,
            {.103f, 1.89f, .74f, .66f}, {.77f, .89f, 1.06f, .67f, 10, 16, 4.73f},
            {{Grit, .59f}, {Body, .74f}, {Colour, .37f}, {Roughness, .31f}, {Effort, 1.22f}});

        add("Pearl Toad", "Pig Frog", "Pelagic", "Pulsed Deep",
            "A hollow shell traps the clicks of two organs. Let the slower pulse fall across the quick one.",
            {{O::Tymbal, .71f, .43f, .23f}, {O::Nasal, .61f, .52f, .76f}, 12, .46f},
            {{C::Shell, A | B, .79f, .39f}, {C::Sac, I, .89f, .28f}, {C::Melon, I, .61f, .37f}}, II | III,
            {.013f, .57f, .75f, .23f}, {1.19f, .91f, 1.18f, .7f, 8, 9, 5.8f},
            {{Body, .8f}, {Colour, .34f}, {Grit, .43f}, {Resonance, .68f}});

        add("Tidal Cat", "House Cat", "Pelagic", "Soft Clear",
            "A questioning cry bends around a fine underwater whistle. Try two gentle rising notes.",
            {{O::Larynx, .37f, .57f, .49f}, {O::Nasal, .45f, .72f, .1f}, .1f, .38f},
            {{C::Mouth, A, .38f, .34f}, {C::Melon, B, .49f, .56f}, {C::Sac, I | II, .5f, .64f}}, I | III,
            {.071f, 1.19f, .79f, .46f}, {.93f, .96f, 1.1f, .59f, 8, 21, 5.61f},
            {{Teeth, .62f},
             {Tongue, .63f},
             {Nose, .21f},
             {Gape, .47f},
             {Length, .84f},
             {Colour, .58f},
             {Air, .16f}});

        add("Deepwater Owl", "Spotted Owl", "Pelagic", "Dark Soft",
            "A huge soft throat surrounds a small tymbal. Low hoots carry a faint rustle on the ends.",
            {{O::Baleen, .97f, .26f, .15f}, {O::Tymbal, .33f, .51f, .39f}, 19, .19f},
            {{C::Sac, A, .95f, .59f}, {C::Shell, B, .42f, .72f}, {C::Melon, I | II, .83f, .75f}}, III,
            {.19f, 2.14f, .87f, .91f}, {.75f, .97f, 1.17f, .68f, 10, 14, 3.41f},
            {{Colour, .21f}, {Air, .13f}, {Material, .82f}, {Effort, 1.13f}});

        add("Sand Runner", "Ground Squirrel", "Burrowers", "Bright Pulsed",
            "A tiny throat projects through a scraped cheek plate. Alternate high notes with soft peeps.",
            {{O::File, .24f, .82f, .71f}, {O::Larynx, .28f, .71f, .81f}, 0, .65f},
            {{C::Mouth, B, .25f, .37f}, {C::Plate, A | I, .33f, .44f}}, II, {.008f, .42f, .58f, .12f},
            {.67f, .81f, .96f, .78f, 6, 10, 8.76f},
            {{Teeth, .76f}, {Gape, .36f}, {Length, .68f}, {Colour, .74f}, {Grit, .47f}});

        add("Velvet Ox", "Bison", "Burrowers", "Deep Warm",
            "Slow wings vibrate against a heavy chest. The larynx and shell feed one broad mouth.",
            {{O::Larynx, .91f, .31f, .38f}, {O::Wing, .82f, .29f, .26f}, -12, .43f},
            {{C::Shell, B, .89f, .54f}, {C::Mouth, I | A, .8f, .51f}}, II, {.125f, 1.82f, .88f, .62f},
            {.88f, .93f, 1.13f, .75f, 10, 13, 3.63f},
            {{Throat, .72f},
             {Length, 1.36f},
             {Gape, .48f},
             {Body, .85f},
             {Roughness, .37f},
             {Colour, .28f},
             {Effort, 1.27f}});

        add("Moss Purr", "Purring Cat", "Burrowers", "Soft Pulsed",
            "A wing hum catches in a row of flexible ribs. Let the two rhythms cross in the low register.",
            {{O::Wing, .69f, .41f, .47f}, {O::Tymbal, .61f, .4f, .66f}, .1f, .34f},
            {{C::Plate, A, .66f, .68f}, {C::Shell, I | B, .76f, .66f}, {C::Membrane, II, .68f, .62f}},
            I | III, {.14f, 1.53f, .85f, .56f}, {1.16f, .92f, 1.1f, .73f, 10, 10, 4.36f},
            {{Body, .72f}, {Colour, .29f}, {Grit, .38f}, {Roughness, .32f}});

        add("Dune Singer", "Coyote", "Burrowers", "Airy Grainy",
            "A serrated bill colours a long rising cry. Reduce the scraper to uncover the syrinx.",
            {{O::Syrinx, .48f, .59f, .47f}, {O::File, .55f, .58f, .54f}, 12, .31f},
            {{C::Tube, A, .62f, .38f}, {C::Plate, B, .48f, .51f}, {C::Mouth, I | II, .51f, .37f}}, III,
            {.069f, 1.27f, .82f, .37f}, {1.08f, .99f, 1.16f, .58f, 12, 21, 5.27f},
            {{Beak, .84f},
             {Teeth, .81f},
             {Tongue, .72f},
             {Gape, .63f},
             {Air, .21f},
             {Grit, .53f},
             {Colour, .57f}});

        add("Cavern Wolf", "Grey Wolf", "Burrowers", "Dark Swell",
            "A second, deep fold returns air to a long throat. Hold a fifth and listen for the lower howl.",
            {{O::Larynx, .73f, .56f, .34f}, {O::Baleen, .88f, .31f, .19f}, -12, .5f},
            {{C::Sac, B, .89f, .47f}, {C::Tube, A | I, .84f, .39f}, {C::Mouth, II, .76f, .51f}}, I | III,
            {.24f, 2.39f, .93f, 1.01f}, {.79f, .93f, 1.12f, .64f, 13, 25, 3.72f},
            {{Body, .79f}, {Throat, .76f}, {Length, 1.26f}, {Nose, .28f}, {Air, .18f}, {Colour, .35f}});

        add("Salt Beetle", "Field Cricket", "Burrowers", "Trill Grainy",
            "A scraper and a tymbal drive opposite sides of a thin shell. Tap rapidly, then sustain.",
            {{O::File, .49f, .63f, .58f}, {O::Tymbal, .38f, .74f, .89f}, 7, .52f},
            {{C::Plate, A, .44f, .36f}, {C::Shell, B, .35f, .31f}, {C::Shell, I | II, .59f, .47f}}, III,
            {.012f, .59f, .68f, .16f}, {1.22f, .93f, 1.19f, .71f, 8, 13, 7.38f},
            {{Colour, .65f}, {Grit, .63f}, {Roughness, .39f}, {Body, .66f}});

        // Contrasting organs produce a compound call within a single body.
        add("Blue Shoal", "Bottlenose", "Chorus", "Airy Swell",
            "A deep fold shadows the whistle through a membrane. Hold an open fifth under a high melody.",
            {{O::Nasal, .37f, .66f, .18f}, {O::Baleen, .78f, .42f, .24f}, -12.1f, .47f},
            {{C::Melon, A, .39f, .45f}, {C::Sac, B, .74f, .61f}, {C::Membrane, I | II, .52f, .48f}}, I | III,
            {.143f, 1.81f, .91f, .67f}, {.86f, .97f, 1.04f, .73f, 8, 17, 5.23f},
            {{Air, .18f}, {Colour, .55f}, {Closure, .37f}, {Resonance, .66f}});

        add("Orchard Ghosts", "Great Horned Owl", "Chorus", "Dark Warm",
            "A soft larynx sings a fifth above the syrinx. Let the last hoot trail off before answering.",
            {{O::Syrinx, .68f, .42f, .29f}, {O::Larynx, .66f, .38f, .27f}, 7, .37f},
            {{C::Tube, A, .62f, .59f}, {C::Sac, B, .71f, .68f}, {C::Mouth, I | II, .67f, .63f}}, III,
            {.174f, 1.99f, .89f, .78f}, {.72f, .83f, 1.09f, .77f, 7, 12, 3.82f},
            {{Gape, .4f}, {Beak, .56f}, {Length, 1.13f}, {Colour, .31f}, {Body, .66f}, {Air, .18f}});

        add("Silk Choir", "Human", "Chorus", "Soft Airy",
            "A wing hum sits above the vowel. Sustain a note, then add words to the same melody.",
            {{O::Larynx, .56f, .5f, .41f}, {O::Wing, .35f, .66f, .61f}, 12.1f, .27f},
            {{C::Mouth, A, .52f, .41f}, {C::Plate, B, .34f, .61f}, {C::Membrane, I | II, .51f, .56f}},
            I | III, {.153f, 2.21f, .9f, .83f}, {.96f, .85f, .98f, .74f, 9, 19, 5.14f},
            {{Gape, .63f},
             {Throat, .67f},
             {Nose, .18f},
             {Air, .22f},
             {Membrane, .29f},
             {Colour, .47f},
             {SpeechMix, 1.f}});

        add("Reed Dancers", "River Otter", "Chorus", "Bright Pulsed",
            "Two throat sacs answer the tapping of flexible ribs. Leave a breath between short climbing "
            "runs.",
            {{O::Larynx, .34f, .66f, .72f}, {O::Tymbal, .31f, .79f, .24f}, 12, .44f},
            {{C::Sac, A, .36f, .37f}, {C::Sac, B, .23f, .28f}, {C::Mouth, I | II, .38f, .34f}}, II | III,
            {.023f, .77f, .65f, .24f}, {1.36f, .89f, 1.08f, .7f, 7, 15, 7.79f},
            {{Colour, .74f}, {Teeth, .68f}, {Length, .79f}, {Tongue, .72f}, {Closure, .4f}, {Grit, .41f}});

        add("Golden Swarm", "Cicada", "Chorus", "Bright Trill",
            "A birdlike trill rises from a trembling shell. Spread the notes of a chord over several beats.",
            {{O::Tymbal, .53f, .68f, .82f}, {O::Syrinx, .39f, .65f, .59f}, 12, .62f},
            {{C::Shell, A, .45f, .38f},
             {C::Tube, B, .3f, .37f},
             {C::Plate, I, .43f, .49f},
             {C::Membrane, II | III, .44f, .35f}},
            II | IV, {.158f, 1.97f, .88f, .69f}, {1.13f, .91f, 1.1f, .78f, 8, 14, 7.56f},
            {{Colour, .71f}, {Air, .09f}, {Grit, .38f}, {Twin, .25f}, {Interval, 0}, {Resonance, .68f}});

        add("Night Weaver", "Mourning Dove", "Chorus", "Warm Swell",
            "A file brushes the edge of a soft coo. Hold a low third and listen for the wing above it.",
            {{O::Larynx, .63f, .4f, .31f}, {O::File, .54f, .49f, .25f}, 12, .32f},
            {{C::Sac, A, .73f, .58f},
             {C::Mouth, I, .64f, .53f},
             {C::Plate, B, .49f, .69f},
             {C::Shell, II | III, .67f, .55f}},
            II | IV, {.272f, 2.58f, .93f, 1.04f}, {.77f, .94f, 1.09f, .74f, 10, 16, 4.51f},
            {{Beak, .44f},
             {Gape, .43f},
             {Length, 1.11f},
             {Air, .17f},
             {Sac, .31f},
             {Colour, .41f},
             {Body, .63f}});

        // Oddities. Short attacks and low sustain let the shells ring between
        // notes. All can still be held for a quieter, continuous sound.
        collection = 2;
        add("Quartz Wren", "Chickadee", "Bells", "Clear Bright",
            "A crystal shell catches the edge of a whistle. Roll a high chord from the top down.",
            {{O::Nasal, .32f, .78f, .15f}, {O::Tymbal, .22f, .51f, .39f}, 19, .23f},
            {{C::Shell, B, .23f, .11f}, {C::Plate, A, .44f, .25f}, {C::Tube, I | II, .26f, .21f}}, II | III,
            {.006f, .71f, .29f, .54f}, {1.22f, .71f, .83f, .87f, 4, 5, 7.8f},
            {{Air, .049f}, {Closure, .37f}, {Roughness, .05f}, {Colour, .71f}, {Material, .24f}});

        add("Porcelain Toad", "Bullfrog", "Bells", "Warm Pulsed",
            "A hollow cheek and a hard palate catch each tap. Try low octaves with a light touch.",
            {{O::Tymbal, .83f, .23f, .14f}, {O::Baleen, .71f, .29f, .49f}, 0, .33f},
            {{C::Shell, A, .72f, .23f}, {C::Sac, B, .8f, .34f}, {C::Membrane, I | II, .58f, .32f}}, I | III,
            {.005f, .37f, .31f, .17f}, {1.18f, .92f, .94f, .72f, 8, 9, 4.43f},
            {{Air, .08f}, {Closure, .52f}, {Colour, .39f}, {Material, .32f}, {Effort, 1.26f}});

        add("Glass Minnow", "Porpoise", "Bells", "Airy Clear",
            "A little shell hangs from each nasal sac. Cascade through three notes and hold the last.",
            {{O::Nasal, .21f, .79f, .78f}, {O::Nasal, .54f, .47f, .09f}, -12, .37f},
            {{C::Shell, A, .19f, .17f}, {C::Shell, B, .53f, .19f}, {C::Melon, I | II, .29f, .27f}},
            I | II | III, {.012f, 1.36f, .38f, .64f}, {1.31f, .75f, 1.03f, .81f, 5, 11, 6.41f},
            {{Air, .11f}, {Grit, .17f}, {Closure, .51f}, {Roughness, .16f}, {Material, .41f}});

        add("Tin Halo", "Sandhill Crane", "Bells", "Trill Grainy",
            "A taut plate rings around a long metallic call. Keep a quiet pedal note under short accents.",
            {{O::File, .75f, .83f, .81f}, {O::Syrinx, .42f, .61f, .57f}, .1f, .55f},
            {{C::Plate, A, .55f, .14f}, {C::Tube, B, .68f, .36f}, {C::Shell, I | II, .47f, .18f}}, A | III,
            {.025f, .94f, .48f, .78f}, {.91f, .93f, .87f, .76f, 5, 13, 6.51f},
            {{Colour, .73f},
             {Roughness, .36f},
             {Closure, .57f},
             {Material, .29f},
             {Twin, .36f},
             {Interval, 12}});

        // The scraper cadence is proportional to 1.9 + 19 * pulse^2.
        // The first two rates are close to 4 and 6 strokes per second
        // before contact fluctuations. The third patch trades a fixed
        // ratio for two almost equal rates that drift in and out of sync.
        add("Watch Beetle", "Field Cricket", "Clocks", "Pulsed Clear",
            "Two scrapers play three strokes against two. Hold a middle D and tap along.",
            {{O::File, .42f, .48f, .332f}, {O::File, .64f, .31f, .465f}, 12, .81f},
            {{C::Plate, A, .65f, .24f}, {C::Plate, B, .28f, .21f}, {C::Shell, I | II, .5f, .47f}},
            I | II | III, {.008f, .86f, .88f, .14f}, {1, .63f, .91f, .87f, 3, 5, 4.56f},
            {{Colour, .48f}, {Closure, .34f}, {Material, .51f}, {Roughness, .08f}, {Effort, 1.13f}});

        add("Thirteen Steps", "Ground Squirrel", "Clocks", "Bright Trill",
            "A ratchet cuts across a slower nasal chatter. Stagger two keys a beat apart.",
            {{O::Nasal, .46f, .69f, .6f}, {O::File, .3f, .54f, .765f}, 7, .54f},
            {{C::Melon, A, .42f, .35f}, {C::Plate, B, .28f, .19f}, {C::Shell, I | II, .34f, .27f}}, II | III,
            {.014f, .59f, .75f, .24f}, {1, .82f, .96f, .74f, 7, 9, 8.73f},
            {{Effort, 1.11f}, {Roughness, .21f}, {Colour, .67f}, {Air, .055f}, {Closure, .59f}});

        add("Clockwork Pup", "Coyote", "Clocks", "Warm Pulsed",
            "Two files almost agree on the beat. Hold a low note until the strokes separate.",
            {{O::File, .85f, .32f, .247f}, {O::File, .5f, .42f, .272f}, 7, .77f},
            {{C::Shell, A, .73f, .37f}, {C::Tube, B, .44f, .42f}, {C::Sac, I | II, .62f, .38f}}, I | III,
            {.018f, 1.27f, .85f, .22f}, {.83f, .83f, 1.09f, .75f, 7, 10, 4.47f},
            {{Material, .71f}, {Roughness, .12f}, {Effort, 1.19f}, {Colour, .44f}});

        add("Split Second", "Grasshopper", "Clocks", "Pulsed Bright",
            "Fine ribs flick against a taut shell. Play short, offbeat notes and vary the velocity.",
            {{O::Tymbal, .19f, .81f, .09f}, {O::Tymbal, .46f, .34f, .32f}, 12, .61f},
            {{C::Shell, A, .58f, .21f}, {C::Plate, B, .31f, .16f}, {C::Membrane, I | II, .41f, .26f}},
            A | I | III, {.003f, .23f, .25f, .078f}, {1.44f, .76f, .91f, .76f, 5, 6, 8.91f},
            {{Closure, .48f}, {Material, .29f}, {Roughness, .26f}, {Colour, .74f}});

        // A low core with a quicker, differently coloured edge.
        add("Cellar Dragon", "Alligator", "Bass", "Deep Grainy",
            "A growl seethes around a broad pair of wings. Try a syncopated riff below middle C.",
            {{O::Larynx, .9f, .5f, .74f}, {O::Wing, .91f, .37f, .81f}, -12, .72f},
            {{C::Mouth, A, .8f, .35f}, {C::Shell, B, .83f, .39f}, {C::Plate, I | II, .76f, .32f}},
            I | II | III, {.017f, .67f, .7f, .22f}, {1.24f, .86f, .87f, .77f, 8, 8, 4.17f},
            {{Gape, .68f},
             {Effort, 1.42f},
             {Closure, .68f},
             {Material, .48f},
             {Teeth, .96f},
             {Length, 1.21f},
             {Roughness, .57f},
             {Body, .91f},
             {Grit, .63f},
             {Membrane, .43f}});

        add("Tar Bubble", "Pig Frog", "Bass", "Deep Pulsed",
            "A small valve pops above a heavy fold. Leave a gap between low notes for the pressure to fall.",
            {{O::Baleen, .84f, .37f, .83f}, {O::Nasal, .31f, .63f, .91f}, 19, .21f},
            {{C::Sac, A, .86f, .34f}, {C::Melon, B, .51f, .38f}, {C::Sac, I | II, .71f, .29f}}, I | III,
            {.027f, .44f, .55f, .27f}, {1.36f, .92f, 1.2f, .64f, 11, 8, 3.6f},
            {{Effort, 1.21f}, {Closure, .64f}, {Material, .78f}, {Roughness, .36f}, {Colour, .36f}});

        add("Iron Ox", "Bison", "Bass", "Dark Trill",
            "A buzzing chest plate drives the throat. Repeated low fifths bring out the horn.",
            {{O::Tymbal, .88f, .58f, .96f}, {O::Larynx, .76f, .43f, .17f}, .1f, .83f},
            {{C::Plate, A, .86f, .36f}, {C::Tube, I | B, .81f, .34f}, {C::Mouth, II, .74f, .41f}}, B | III,
            {.039f, 1.15f, .81f, .34f}, {.84f, .89f, 1.05f, .71f, 8, 13, 3.31f},
            {{Body, .71f},
             {Closure, .61f},
             {Gape, .57f},
             {Throat, .67f},
             {Length, 1.33f},
             {Colour, .34f},
             {Grit, .51f}});

        add("Old Engine", "Purring Cat", "Bass", "Deep Warm",
            "Unequal wings churn against a hollow flank. Hold one bass note and bend it up a tone.",
            {{O::Wing, .9f, .29f, .62f}, {O::Wing, .66f, .67f, .93f}, -11.9f, .61f},
            {{C::Membrane, A | B, .81f, .61f}, {C::Shell, I, .82f, .34f}, {C::Tube, B, .92f, .54f}},
            A | II | III, {.084f, 1.77f, .95f, .47f}, {.8f, .94f, 1.08f, .76f, 10, 13, 3.22f},
            {{Closure, .61f}, {Material, .82f}, {Colour, .28f}, {Effort, 1.23f}, {Roughness, .41f}});

        // All four keep an open path through a mouth for optional lyrics.
        add("Paper Saint", "Human", "Visions", "Soft Airy",
            "Thin ribs buzz behind a breathy vowel. Roll a quiet chord and let the notes overlap.",
            {{O::Larynx, .5f, .46f, .35f}, {O::Tymbal, .19f, .51f, .48f}, 12, .12f},
            {{C::Membrane, B, .26f, .54f}, {C::Tube, A | I, .53f, .55f}, {C::Mouth, II, .51f, .55f}}, III,
            {.21f, 2.43f, .91f, 1.12f}, {.8f, .84f, .88f, .83f, 7, 14, 4.71f},
            {{Air, .35f},
             {Nose, .22f},
             {Gape, .57f},
             {Closure, .4f},
             {SpeechMix, 1},
             {Material, .69f},
             {Grit, .38f}});

        add("Moon Eater", "Bull Elk", "Visions", "Dark Swell",
            "A narrow throat carries a subharmonic growl. Try the word moon on a low A.",
            {{O::Larynx, .81f, .54f, .19f}, {O::Baleen, .86f, .52f, .43f}, -12, .42f},
            {{C::Sac, B, .89f, .52f}, {C::Mouth, I | A, .79f, .51f}, {C::Tube, II, .94f, .47f}}, II | III,
            {.26f, 2.37f, .94f, 1.23f}, {.68f, .97f, 1.19f, .67f, 11, 21, 3.38f},
            {{Air, .16f},
             {Throat, .29f},
             {Gape, .46f},
             {Length, 1.31f},
             {Membrane, .51f},
             {Sac, .44f},
             {Grit, .42f}});

        add("Amber Teeth", "Raven", "Visions", "Grainy Bright",
            "Air hisses between teeth inside a bill. Try the phrase six silver seeds.",
            {{O::Syrinx, .48f, .7f, .52f}, {O::Nasal, .43f, .62f, .63f}, 12, .27f},
            {{C::Tube, A, .39f, .32f}, {C::Melon, B, .46f, .48f}, {C::Mouth, I | II, .41f, .21f}}, III,
            {.018f, .73f, .77f, .25f}, {1.14f, .91f, 1.09f, .77f, 7, 13, 6.34f},
            {{Air, .27f},
             {SpeechMix, 1},
             {Teeth, .94f},
             {Beak, .68f},
             {Gape, .54f},
             {Grit, .84f},
             {Tongue, .62f}});

        add("Salt Cathedral", "Human", "Visions", "Clear Swell",
            "One throat branches into two vaulted mouths. Sustain an open vowel and raise the mod wheel.",
            {{O::Larynx, .55f, .56f, .28f}, {O::Syrinx, .39f, .53f, .42f}, 12, .37f},
            {{C::Mouth, A, .62f, .44f}, {C::Mouth, B, .37f, .28f}, {C::Membrane, I | II, .68f, .48f}},
            I | II | III, {.34f, 2.88f, .94f, 1.46f}, {.78f, .82f, .89f, .83f, 5, 16, 4.42f},
            {{Gape, .71f},
             {Nose, .15f},
             {Air, .16f},
             {Throat, .72f},
             {Grit, .32f},
             {Colour, .52f},
             {SpeechMix, 1}});

        // Near-unison or octave pairs for long lines. Let the two sides of
        // each resonator network hold different amounts of energy.
        add("Ice Shelf", "Humpback Song", "Drift", "Deep Swell",
            "Two great folds press against one cold shell. Hold a low fifth and let it settle.",
            {{O::Baleen, .93f, .35f, .11f}, {O::Baleen, .66f, .72f, .69f}, .1f, .59f},
            {{C::Sac, A, .95f, .56f},
             {C::Sac, B, .62f, .44f},
             {C::Shell, I | II, .92f, .29f},
             {C::Tube, III, .82f, .63f}},
            I | III | IV, {.56f, 3.94f, .96f, 1.57f}, {.49f, .98f, 1.21f, .73f, 11, 14, 2.61f},
            {{Air, .17f}, {Effort, 1.22f}, {Closure, .57f}, {Material, .83f}, {Colour, .31f}});

        add("Kelp Harp", "Bottlenose", "Drift", "Warm Clear",
            "A plucked wing tip sets a long whistle ringing. Run a broken chord up through the middle keys.",
            {{O::Nasal, .57f, .61f, .17f}, {O::File, .47f, .83f, .17f}, 12, .34f},
            {{C::Tube, A, .68f, .51f}, {C::Plate, B, .47f, .27f}, {C::Membrane, I | II, .56f, .37f}}, I | III,
            {.007f, 1.73f, .33f, .83f}, {.84f, .85f, .96f, .82f, 5, 8, 5.62f},
            {{Air, .09f}, {Colour, .48f}, {Roughness, .09f}, {Material, .48f}, {Effort, 1.1f}});

        add("Diving Bell", "Orca", "Drift", "Dark Pulsed",
            "A low whistle echoes inside nested shells. Tap an octave, then hold both keys.",
            {{O::Nasal, .72f, .49f, .54f}},
            {{C::Shell, A, .39f, .16f}, {C::Shell, I, .76f, .14f}, {C::Melon, II, .69f, .52f}}, A | II | III,
            {.012f, 1.13f, .5f, .61f}, {.91f, .89f, 1.12f, .71f, 9, 12, 4.39f},
            {{Closure, .65f}, {Air, .17f}, {Colour, .27f}, {Material, .46f}, {Effort, 1.28f}});

        add("River Ghost", "Common Loon", "Drift", "Soft Airy",
            "One high wing beats above a hushed breath. Overlap a descending line by half a beat.",
            {{O::Baleen, .63f, .39f, .74f}, {O::Wing, .74f, .34f, .38f}, 12.1f, .27f},
            {{C::Membrane, A, .63f, .61f}, {C::Melon, B, .62f, .66f}, {C::Tube, I | II, .71f, .52f}}, III,
            {.29f, 2.19f, .88f, 1.38f}, {.66f, .98f, 1.16f, .58f, 13, 22, 4.13f},
            {{Air, .36f}, {Material, .81f}, {Colour, .29f}, {Effort, .89f}, {Closure, .31f}});

        // Fast attacks to bring out the squeaks, chirps and clicks in a riff.
        add("Brass Gnat", "Canada Goose", "Fairground", "Bright Trill",
            "A tiny wing hums through a flared nasal tube. Play a loud note, two soft taps, then repeat.",
            {{O::Wing, .23f, .82f, .92f}, {O::Syrinx, .49f, .63f, .83f}, -12, .65f},
            {{C::Tube, A, .37f, .23f}, {C::Mouth, B, .45f, .29f}, {C::Plate, I | II, .41f, .37f}}, II | III,
            {.016f, .46f, .53f, .15f}, {1.58f, .82f, 1.13f, .72f, 6, 13, 7.38f},
            {{Beak, .81f}, {Gape, .57f}, {Nose, .63f}, {Closure, .62f}, {Colour, .77f}, {Roughness, .33f}});

        add("Rubber Duck", "House Cat", "Fairground", "Warm Pulsed",
            "A yielding membrane stretches across a short bill. Hop between low squeaks and high replies.",
            {{O::Larynx, .35f, .61f, .67f}},
            {{C::Sac, A, .34f, .28f}, {C::Mouth, I, .32f, .27f}, {C::Membrane, II, .41f, .19f}}, II | III,
            {.011f, .42f, .52f, .14f}, {1.69f, .98f, 1.36f, .48f, 10, 19, 8.32f},
            {{Beak, .89f},
             {Teeth, 0},
             {Gape, .39f},
             {Membrane, .83f},
             {Nose, .38f},
             {Length, .66f},
             {Colour, .73f}});

        add("Jack in the Box", "Killdeer", "Fairground", "Pulsed Grainy",
            "A flat spring snaps against a chirping shell. Jump a twelfth and give the top note a kick.",
            {{O::Tymbal, .38f, .71f, .46f}, {O::File, .24f, .44f, .91f}, 19, .35f},
            {{C::Plate, A | B, .35f, .19f}, {C::Shell, I, .41f, .18f}, {C::Sac, B, .28f, .45f}}, I | II | III,
            {.005f, .33f, .38f, .19f}, {1.37f, .93f, 1.24f, .65f, 11, 11, 8.03f},
            {{Closure, .61f}, {Roughness, .42f}, {Material, .37f}, {Effort, 1.18f}, {Colour, .69f}});

        add("Fizz Lizard", "Green Treefrog", "Fairground", "Bright Pulsed",
            "Little clicks fizz over a bubbling throat. Hold one key and peck at a third above it.",
            {{O::Nasal, .19f, .87f, .91f}, {O::Wing, .44f, .57f, .89f}, -12, .49f},
            {{C::Shell, A, .32f, .27f}, {C::Sac, B, .48f, .35f}, {C::Membrane, I | II, .44f, .29f}},
            A | II | III, {.021f, .78f, .72f, .29f}, {1.56f, .97f, 1.17f, .69f, 8, 16, 7.81f},
            {{Material, .32f}, {Roughness, .32f}, {Air, .19f}, {Closure, .58f}, {Colour, .69f}});

        // Breath and friction behind the pitched centre.
        add("Lantern Hush", "Poorwill", "Nightfall", "Soft Warm",
            "A whisper of air escapes a padded throat. Spread a chord slowly and release it all at once.",
            {{O::Syrinx, .62f, .34f, .17f}},
            {{C::Mouth, A, .72f, .63f}, {C::Sac, I, .83f, .76f}, {C::Membrane, I, .79f, .73f}}, I | II | III,
            {.37f, 2.93f, .81f, 1.34f}, {.62f, .93f, 1.17f, .75f, 8, 11, 3.46f},
            {{Air, .42f},
             {Closure, .33f},
             {Gape, .38f},
             {Material, .89f},
             {Colour, .24f},
             {Length, 1.18f},
             {Grit, .48f}});

        add("Chimney Bat", "Spotted Bat", "Nightfall", "Dark Grainy",
            "A rough file chatters below a narrow cry. Sweep down the black keys in pairs.",
            {{O::File, .75f, .26f, .59f}, {O::Nasal, .24f, .71f, .43f}, 12, .48f},
            {{C::Tube, A, .85f, .22f},
             {C::Plate, I, .81f, .33f},
             {C::Melon, B, .47f, .61f},
             {C::Membrane, II | III, .64f, .55f}},
            I | IV, {.024f, .68f, .55f, .31f}, {.91f, .88f, 1.22f, .59f, 12, 17, 7.61f},
            {{Colour, .34f}, {Roughness, .62f}, {Closure, .36f}, {Effort, 1.19f}, {Material, .43f}});

        add("Bog Light", "Spotted Owl", "Nightfall", "Airy Trill",
            "A wavering overtone circles the owl. Hold a single high note or a bare fourth.",
            {{O::Syrinx, .58f, .51f, .19f}, {O::Nasal, .23f, .61f, .52f}, 19.1f, .29f},
            {{C::Tube, A, .74f, .53f},
             {C::Sac, I, .78f, .54f},
             {C::Melon, B, .39f, .37f},
             {C::Membrane, I | III, .59f, .48f}},
            II | IV, {.28f, 2.27f, .9f, 1.15f}, {.71f, .97f, 1.24f, .61f, 14, 24, 3.69f},
            {{Air, .24f}, {Closure, .39f}, {Colour, .48f}, {Twin, .21f}, {Interval, 0}, {Material, .74f}});

        add("Velvet Comet", "Grey Wolf", "Nightfall", "Dark Swell",
            "Heavy wings tug a long howl downwards. Press softly and bend the end of the note.",
            {{O::Wing, .91f, .28f, .23f}, {O::Larynx, .78f, .48f, .18f}, .1f, .76f},
            {{C::Shell, A, .89f, .65f}, {C::Mouth, B, .83f, .58f}, {C::Sac, I | II, .84f, .61f}}, II | III,
            {.46f, 3.07f, .93f, 1.48f}, {.57f, .96f, 1.31f, .56f, 15, 27, 3.12f},
            {{Gape, .52f},
             {Nose, .21f},
             {Throat, .77f},
             {Length, 1.33f},
             {Material, .87f},
             {Air, .22f},
             {Colour, .32f}});

        // Slow breathing, differing pulse speeds and long releases.
        add("Aurora Moth", "Bumblebee", "Long Light", "Warm Swell",
            "Silken wings share a throat with a small whistle. Roll alternating sixths across the keyboard.",
            {{O::Wing, .62f, .44f, .37f}, {O::Nasal, .34f, .56f, .19f}, 12, .47f},
            {{C::Plate, A, .68f, .56f},
             {C::Shell, B, .42f, .31f},
             {C::Sac, I | II, .64f, .59f},
             {C::Membrane, III, .56f, .63f}},
            I | IV, {.49f, 3.41f, .95f, 1.37f}, {.62f, .84f, 1.1f, .78f, 8, 13, 3.61f},
            {{Material, .81f}, {Effort, 1.06f}, {Air, .19f}, {Colour, .42f}, {Closure, .37f}});

        add("Glass Monsoon", "Cicada", "Long Light", "Bright Trill",
            "Hard ribs and a fast file set four small plates ringing. Layer notes to thicken the rain.",
            {{O::Tymbal, .34f, .79f, .88f}, {O::File, .31f, .58f, .97f}, 12.1f, .54f},
            {{C::Plate, A, .46f, .37f},
             {C::Plate, B, .29f, .32f},
             {C::Plate, I | II, .36f, .27f},
             {C::Plate, I, .53f, .43f}},
            II | III | IV, {.35f, 2.54f, .82f, 1.13f}, {.83f, .85f, 1.16f, .79f, 7, 11, 5.78f},
            {{Material, .31f}, {Colour, .63f}, {Closure, .48f}, {Roughness, .39f}, {Effort, .97f}});

        add("Horizon Finch", "Hermit Thrush", "Long Light", "Clear Airy",
            "A long throat carries a tiny bird call above the swell. Give each chord time to open.",
            {{O::Baleen, .82f, .37f, .38f}, {O::Syrinx, .21f, .73f, .74f}, 12, .46f},
            {{C::Tube, A, .87f, .49f},
             {C::Tube, B, .26f, .37f},
             {C::Mouth, II, .36f, .44f},
             {C::Membrane, I | III, .68f, .57f}},
            I | III | IV, {.41f, 3.19f, .92f, 1.29f}, {.69f, .94f, 1.08f, .74f, 9, 19, 5.11f},
            {{Material, .59f}, {Beak, .74f}, {Gape, .46f}, {Air, .21f}, {Colour, .54f}, {Grit, .28f}});

        add("Last Eclipse", "Humpback", "Long Light", "Deep Swell",
            "A deep return sac feeds a second, softer throat. Add a high note to a low chord and wait.",
            {{O::Baleen, .92f, .42f, .21f}, {O::Larynx, .63f, .49f, .46f}, 12, .44f},
            {{C::Sac, A, .97f, .46f},
             {C::Tube, B, .69f, .45f},
             {C::Mouth, I | II, .68f, .57f},
             {C::Membrane, I | III, .87f, .57f}},
            I | III | IV, {.68f, 4.18f, .97f, 1.74f}, {.54f, .9f, 1.09f, .78f, 9, 15, 3.48f},
            {{Gape, .56f},
             {Length, 1.12f},
             {Nose, .16f},
             {Grit, .31f},
             {Air, .18f},
             {Membrane, .29f},
             {Colour, .39f},
             {Throat, .65f},
             {Material, .7f}});
        return all;
    }();
    return sounds;
}
} // namespace fauna
