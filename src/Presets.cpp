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
struct PartnerVoice
{
    const char* name = nullptr;
    int interval = 0;
    float amount = 0, spread = .58f;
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
                       int outlets, Envelope env, Performance song, std::initializer_list<Adjustment> edits,
                       PartnerVoice partner = {})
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
            p[Duet] = 0;
            if (partner.name)
            {
                p[Partner] = float(profile(partner.name));
                p[Interval] = float(partner.interval);
                p[Duet] = partner.amount;
                p[Width] = partner.spread;
            }
            for (const auto& [parameter, value] : edits)
                p[parameter] = value;

            p[Volume] = trim.at(all.size());
            // Every specimen speaks through its own anatomy from the first key.
            // A musician may add an independent articulation score afterwards.
            Preset preset{name, {}, p, {}, collection, family, tags, description};
            if (partner.name)
                preset.tags += " Duet";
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
            "Two birds curl around the same pitch. Hold a single key and follow the left and right voices.",
            {{O::Syrinx, .23f, .79f, .86f}}, {{C::Tube, A, .2f, .39f}, {C::Mouth, I, .28f, .42f}}, II,
            {.019f, .63f, .74f, .21f}, {1.42f, .93f, 1.11f, .61f, 10, 17, 8.72f},
            {{Colour, .79f}, {Stretch, .65f}, {Length, .65f}, {Gape, .43f}, {Material, .31f}, {Air, .065f}},
            {"Crowned Sparrow", 0, .53f, .91f});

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
            "Two loons carry one long rising call. Play across the middle octave with generous overlap.",
            {{O::Syrinx, .61f, .56f, .34f}},
            {{C::Tube, A, .69f, .36f}, {C::Sac, A, .45f, .59f}, {C::Mouth, I | II, .57f, .38f}}, III,
            {.178f, 1.85f, .86f, .69f}, {.89f, .97f, 1.15f, .61f, 8, 22, 4.53f},
            {{Colour, .46f}, {Body, .58f}, {Length, 1.18f}, {Gape, .48f}, {Beak, .97f}, {Air, .09f}},
            {"Common Loon", 0, .32f, .98f});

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
            "A second wolf joins in unison. Hold the note until the two howls begin to diverge.",
            {{O::Larynx, .68f, .51f, .4f}}, {{C::Mouth, A, .67f, .43f}}, I, {.22f, 2.28f, .91f, .72f},
            {.97f, .91f, 1.12f, .62f, 11, 21, 4.77f},
            {{Body, .71f},
             {Colour, .44f},
             {Length, 1.19f},
             {Throat, .67f},
             {Air, .2f},
             {Gape, .58f},
             {Nose, .17f},
             {Grit, .29f}},
            {"Grey Wolf", 0, .46f, .86f});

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
            "A pair of frogs call across a reed bed. Hold a single note to hear two sacs swell and relax.",
            {{O::Larynx, .24f, .72f, .86f}}, {{C::Sac, A, .31f, .35f}, {C::Membrane, I, .32f, .38f}}, I | II,
            {.034f, .68f, .67f, .18f}, {1.39f, .89f, 1.17f, .69f, 9, 18, 8.81f},
            {{Colour, .76f}, {Body, .33f}, {Grit, .39f}, {Roughness, .3f}, {Effort, 1.19f}},
            {"Green Treefrog", 0, .54f, .97f});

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

        // The last six specimens each have a partner with its own movement.
        add("Blue Shoal", "Bottlenose", "Chorus", "Airy Swell",
            "High whistles cross below the surface as two animals weave around the same note.",
            {{O::Nasal, .37f, .66f, .18f}, {O::Baleen, .78f, .42f, .24f}, -12, .33f},
            {{C::Melon, A, .39f, .45f}, {C::Sac, B, .74f, .61f}, {C::Membrane, I | II, .52f, .48f}}, I | III,
            {.143f, 1.81f, .91f, .67f}, {.86f, .97f, 1.04f, .73f, 8, 17, 5.23f},
            {{Air, .18f}, {Colour, .55f}, {Blend, .27f}, {Resonance, .66f}},
            {"Humpback Song", 0, .48f, .95f});

        add("Orchard Ghosts", "Great Horned Owl", "Chorus", "Dark Warm",
            "A soft larynx and a syrinx open into a common bill. Try a single note against the partner's "
            "fifth.",
            {{O::Syrinx, .68f, .42f, .29f}, {O::Larynx, .66f, .38f, .27f}, -.1f, .39f},
            {{C::Tube, A, .62f, .59f}, {C::Sac, B, .71f, .68f}, {C::Mouth, I | II, .67f, .63f}}, III,
            {.174f, 1.99f, .89f, .78f}, {.72f, .83f, 1.09f, .77f, 7, 12, 3.82f},
            {{Gape, .4f}, {Beak, .56f}, {Length, 1.13f}, {Colour, .31f}, {Body, .66f}, {Air, .18f}},
            {"Mourning Dove", 7, .35f, .79f});

        add("Silk Choir", "Human", "Chorus", "Soft Airy",
            "A pair of winged singers breathe through thin membranes. Try a sustained note, then add words.",
            {{O::Larynx, .56f, .5f, .41f}, {O::Wing, .35f, .66f, .61f}, 12, .22f},
            {{C::Mouth, A, .52f, .41f}, {C::Plate, B, .34f, .61f}, {C::Membrane, I | II, .51f, .56f}},
            I | III, {.153f, 2.21f, .9f, .83f}, {.96f, .85f, .98f, .74f, 9, 19, 5.14f},
            {{Gape, .63f},
             {Throat, .67f},
             {Nose, .18f},
             {Air, .22f},
             {Blend, .31f},
             {Colour, .47f},
             {SpeechMix, 1.f}},
            {"Timber Wolf", 0, .4f, .85f});

        add("Reed Dancers", "River Otter", "Chorus", "Bright Pulsed",
            "Two throat sacs answer the tapping of flexible ribs. Leave a breath between short climbing "
            "runs.",
            {{O::Larynx, .34f, .66f, .72f}, {O::Tymbal, .31f, .76f, .59f}, 12, .36f},
            {{C::Sac, A, .36f, .37f}, {C::Sac, B, .23f, .28f}, {C::Mouth, I | II, .38f, .34f}}, II | III,
            {.023f, .77f, .65f, .24f}, {1.36f, .89f, 1.08f, .7f, 7, 15, 7.79f},
            {{Colour, .74f}, {Teeth, .68f}, {Length, .79f}, {Tongue, .72f}, {Blend, .32f}, {Grit, .41f}},
            {"Green Treefrog", 0, .39f, .93f});

        add("Golden Swarm", "Cicada", "Chorus", "Bright Trill",
            "A birdlike trill rises out of a mass of trembling shells. Try a wide chord in slow motion.",
            {{O::Tymbal, .53f, .68f, .82f}, {O::Syrinx, .39f, .65f, .59f}, .1f, .63f},
            {{C::Shell, A, .45f, .38f},
             {C::Tube, B, .3f, .37f},
             {C::Plate, I, .43f, .49f},
             {C::Membrane, II | III, .44f, .35f}},
            II | IV, {.158f, 1.97f, .88f, .69f}, {1.13f, .91f, 1.1f, .78f, 8, 14, 7.56f},
            {{Colour, .71f}, {Air, .09f}, {Grit, .38f}, {Blend, .35f}, {Resonance, .68f}},
            {"Yellow-rumped Warbler", 12, .29f, .96f});

        add("Night Weaver", "Mourning Dove", "Chorus", "Warm Swell",
            "A file drones beneath two soft calls. Press slowly and hear the throat and wing ring together.",
            {{O::Larynx, .63f, .4f, .31f}, {O::File, .54f, .49f, .42f}, 12, .22f},
            {{C::Sac, A, .73f, .58f},
             {C::Mouth, I, .64f, .53f},
             {C::Plate, B, .49f, .69f},
             {C::Shell, II | III, .67f, .55f}},
            II | IV, {.272f, 2.58f, .93f, 1.04f}, {.77f, .94f, 1.09f, .74f, 10, 16, 4.51f},
            {{Beak, .44f},
             {Gape, .43f},
             {Length, 1.11f},
             {Air, .17f},
             {Blend, .32f},
             {Colour, .41f},
             {Body, .63f}},
            {"Field Cricket", 0, .41f, .97f});
        return all;
    }();
    return sounds;
}
} // namespace fauna
