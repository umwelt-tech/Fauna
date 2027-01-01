#include "Ensemble.h"
#include <stdexcept>
#include <string_view>

namespace fauna
{
namespace
{
struct Envelope
{
    float attack, decay, sustain, release;
};
struct Tone
{
    float colour, body, closure, breath;
};
struct Performance
{
    float motion, contour, focus, drift, vibrato, speed;
};
struct PartnerVoice
{
    const char* name = nullptr;
    float interval = 0, amount = 0, spread = .58f;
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
                       const char* script, const char* description, Envelope env, Tone tone, Performance song,
                       std::initializer_list<Adjustment> edits, PartnerVoice partner = {})
        {
            auto p = defaults();
            p[Species] = float(profile(voice));
            if (anatomy(int(p[Species])).bird)
            {
                p[Beak] = 1;
                p[Teeth] = 0;
            }
            p[Attack] = env.attack;
            p[Decay] = env.decay;
            p[Sustain] = env.sustain;
            p[Tail] = env.release;
            p[Colour] = tone.colour;
            p[Body] = tone.body;
            p[Closure] = tone.closure;
            p[Air] = tone.breath;
            p[Feeling] = song.motion;
            p[Depth] = song.contour;
            p[Focus] = song.focus;
            p[Drift] = song.drift;
            p[Vibrato] = song.vibrato;
            p[Speed] = song.speed;
            p[Twin] = 0;
            p[SpeechMix] = .64f;
            p[Roughness] = .12f;
            p[Grit] = .26f;
            p[Nose] = .03f;
            if (partner.name)
            {
                p[Partner] = float(profile(partner.name));
                p[Interval] = partner.interval;
                p[Duet] = partner.amount;
                p[Width] = partner.spread;
            }
            for (const auto& [parameter, value] : edits)
                p[parameter] = value;

            p[Volume] = trim.at(all.size());
            Preset preset{name, script, p, {}, collection, family, tags, description};
            if (partner.name)
                preset.tags += " Duet";
            std::string why;
            if (!tract::compile(script, preset.score, why))
                throw std::logic_error(std::string(name) + " " + why);
            all.push_back(std::move(preset));
        };

        // Keys. Keep the first attack voiced so a soft touch speaks immediately.
        // The thrush's two valves share a key. The tongue rises as the hammer fades.
        add("Thrush Piano", "Hermit Thrush", "Keys", "Warm Clear", "/ oy",
            "A bright strike opens into a thrush's rolling whistle. Hold a chord to hear the birds pull "
            "apart.",
            {.003f, 1.66f, .43f, .32f}, {.63f, .51f, .61f, .025f}, {.68f, .76f, .80f, 4, 8, 6.25f},
            {{Twin, .24f},
             {Interval, 0},
             {Pace, 1.48f},
             {Stretch, .57f},
             {Material, .49f},
             {Effort, 1.12f},
             {Length, 1.21f},
             {SpeechMix, .48f},
             {Resonance, .65f}});
        add("Felt Upright", "Mourning Dove", "Keys", "Dark Warm", "/ uh w uw",
            "A cushioned strike closes to a dove's coo. Play quiet close chords around middle C.",
            {.008f, 1.38f, .47f, .19f}, {.28f, .61f, .41f, .08f}, {.64f, .75f, .85f, 5, 6, 4.42f},
            {{Gape, .39f}, {Throat, .62f}, {Material, .82f}, {Length, 1.23f}, {Pace, 1.26f}, {Sac, .21f}});
        add("Chickadee Celesta", "Chickadee", "Keys", "Bright Clear", "/ iy ei",
            "A small bright strike with a flickering upper fifth. Leave space between high notes.",
            {.004f, 1.15f, .38f, .59f}, {.74f, .23f, .56f, .025f}, {.73f, .71f, .82f, 6, 10, 7.21f},
            {{Twin, .19f},
             {Interval, 19},
             {Length, .76f},
             {Stretch, .65f},
             {Gape, .34f},
             {Pace, 1.91f},
             {Beak, .82f}});
        add("Lake Organ", "Spotted Owl", "Keys", "Clear Sustained", "/ ow uh",
            "A loon hovers an octave above a pulsing owl call. Hold a low note under moving chords.",
            {.023f, .38f, .96f, .13f}, {.41f, .35f, .48f, .065f}, {.61f, .72f, .86f, 5, 7, 3.51f},
            {{Gape, .45f}, {Throat, .68f}, {Resonance, .68f}, {Pace, .85f}, {Sac, .19f}},
            {"Common Loon", 12, .32f, .52f});

        // Plucked strings. Different opening vowels shape the transient before the decay.
        add("Nylon Guitar", "River Otter", "Strings", "Warm Plucked", "/ eh uh",
            "A bright fingertip attack slips into the otter's low murmur. Alternate low and high strings.",
            {.005f, 1.23f, .35f, .27f}, {.46f, .49f, .53f, .052f}, {.68f, .84f, .77f, 7, 9, 5.42f},
            {{Pace, 1.89f}, {SpeechMix, .53f}, {Tongue, .62f}, {Length, 1.08f}, {Gape, .47f}, {Teeth, .63f}});
        add("Dolphin Harp", "Bottlenose", "Strings", "Clear Plucked", "/ uw y iy",
            "A high sliding whistle emerges from a deep vowel. Let open arpeggios overlap.",
            {.006f, 2.12f, .42f, 1.21f}, {.54f, .29f, .44f, .04f}, {.71f, .83f, .79f, 5, 12, 4.24f},
            {{Gape, .31f}, {Throat, .67f}, {Stretch, .66f}, {Resonance, .73f}, {Pace, 1.08f}, {Sac, .34f}});
        add("Pizzicato Bass", "Bison", "Strings", "Dark Plucked Bass", "/ ax ao",
            "A woody attack and a low bison rumble. Try a walking line with short gaps.",
            {.005f, .93f, .34f, .21f}, {.35f, .68f, .65f, .055f}, {.60f, .84f, .84f, 4, 6, 3.72f},
            {{Register, -12},
             {Pace, 2.13f},
             {Length, 1.26f},
             {Material, .75f},
             {Roughness, .18f},
             {Teeth, .34f}});
        add("Prairie Mandolin", "Coyote", "Strings", "Bright Plucked Short", "/ ih ay",
            "A coyote and a shorebird catch each other in unison. Try quick repeated notes.",
            {.002f, .69f, .31f, .17f}, {.71f, .34f, .62f, .035f}, {.67f, .81f, .79f, 6, 9, 6.92f},
            {{Length, .86f}, {Stretch, .72f}, {Material, .31f}, {Gape, .65f}, {Pace, 2.11f}, {Teeth, .71f}},
            {"Killdeer", 0, .45f, .78f});

        // Bowed strings. Move from a fast, tensile attack to heavy, pliant folds.
        add("Catgut Violin", "House Cat", "Strings", "Bright Sustained", "/ y eh",
            "A quick feline scoop into a wavering high cry. Lean into the wheel on long notes.",
            {.055f, .68f, .82f, .28f}, {.69f, .43f, .59f, .12f}, {.83f, .89f, .67f, 8, 21, 6.25f},
            {{Roughness, .19f}, {Stretch, .71f}, {Length, .88f}, {Pace, 1.67f}, {Teeth, .66f}});
        add("Woodland Viola", "Grey Wolf", "Strings", "Warm Grainy Sustained", "/ ah ao",
            "Bow grain beneath a changing wolf vowel. Play legato in the middle register.",
            {.083f, .54f, .78f, .37f}, {.51f, .56f, .56f, .145f}, {.80f, .85f, .69f, 8, 17, 5.43f},
            {{Roughness, .28f}, {Throat, .56f}, {Grit, .32f}, {Pace, .87f}, {Teeth, .71f}});
        add("Timber Cello", "Timber Wolf", "Strings", "Warm Sustained", "/ ow ao",
            "A low howl swells into a wide, trembling vowel. Shape a melody above a held fifth.",
            {.116f, .91f, .84f, .44f}, {.42f, .65f, .54f, .088f}, {.84f, .87f, .72f, 7, 20, 4.83f},
            {{Register, -12},
             {Length, 1.19f},
             {Material, .8f},
             {Gape, .63f},
             {Roughness, .19f},
             {Teeth, .76f}});
        add("Bowed Bass", "Humpback Song", "Strings", "Dark Sustained Bass", "/ uw ow",
            "A long airway gives each whale moan a deep centre. Let the low note unfurl.",
            {.163f, 1.2f, .72f, .52f}, {.26f, .66f, .62f, .09f}, {.75f, .91f, .76f, 6, 10, 3.72f},
            {{Register, -12},
             {Stretch, .26f},
             {Length, 1.39f},
             {Roughness, .23f},
             {Material, .88f},
             {Throat, .73f},
             {Pace, .71f},
             {Teeth, 0},
             {Sac, .37f}});

        add("Silver Flute", "Common Loon", "Winds", "Airy Clear Sustained", "/ uw iy",
            "A soft loon whistle turns towards a narrower, brighter vowel. Play connected high notes.",
            {.039f, .4f, .9f, .19f}, {.58f, .25f, .37f, .238f}, {.73f, .77f, .76f, 6, 12, 5.14f},
            {{Gape, .31f}, {Length, .83f}, {SpeechMix, .57f}, {Pace, 1.27f}, {Beak, .88f}});
        add("Marsh Oboe", "Canada Goose", "Winds", "Bright Grainy", "/ ey ih",
            "A nasal goose call turns to breath at the edges. Try short accented phrases.",
            {.032f, .36f, .76f, .15f}, {.69f, .48f, .66f, .114f}, {.75f, .82f, .73f, 8, 15, 5.82f},
            {{Nose, .38f},
             {Tongue, .7f},
             {Gape, .36f},
             {Material, .32f},
             {Stretch, .68f},
             {Roughness, .17f},
             {Pace, 1.47f},
             {Membrane, .16f}});
        add("Hollow Clarinet", "Great Horned Owl", "Winds", "Warm Clear Sustained", "/ oe w uh",
            "A rounded hoot opens and closes with each breath. Connect low notes and lift into the top "
            "octave.",
            {.028f, .48f, .87f, .18f}, {.38f, .51f, .58f, .086f}, {.69f, .76f, .83f, 4, 9, 5.6f},
            {{Length, 1.18f}, {Gape, .38f}, {Throat, .71f}, {Resonance, .74f}, {Pace, .91f}, {Sac, .28f}});
        add("Pond Bassoon", "Bullfrog", "Winds", "Dark Grainy Bass", "/ er uh",
            "A reedy bullfrog with a swelling throat sac. Alternate detached low notes with smooth replies.",
            {.025f, .49f, .7f, .16f}, {.43f, .61f, .64f, .091f}, {.78f, .83f, .74f, 6, 9, 4.2f},
            {{Register, -12},
             {Length, 1.31f},
             {Nose, .24f},
             {Throat, .65f},
             {Roughness, .27f},
             {Gape, .41f},
             {Material, .47f},
             {Sac, .83f},
             {Teeth, .08f}});

        add("Valley Horn", "Bull Elk", "Brass", "Warm Sustained", "/ w ao ay",
            "A rounded entrance unfolds into the elk's bugle. Give each note time to bloom.",
            {.095f, .91f, .85f, .38f}, {.43f, .58f, .56f, .087f}, {.81f, .95f, .68f, 8, 13, 4.84f},
            {{Pace, 1.26f},
             {Effort, 1.13f},
             {Gape, .61f},
             {Length, 1.13f},
             {Resonance, .71f},
             {SpeechMix, .54f},
             {Teeth, .36f}});
        add("Savanna Trumpet", "Elephant", "Brass", "Bright Clear", "/ ae eh",
            "A quick, high-pressure entrance softens into a brassy cry. Dig in to bring out the bright edge.",
            {.014f, .31f, .73f, .16f}, {.77f, .47f, .69f, .073f}, {.76f, .81f, .77f, 6, 10, 5.9f},
            {{Effort, 1.31f},
             {Length, .88f},
             {Gape, .72f},
             {Material, .36f},
             {Stretch, .74f},
             {Roughness, .14f},
             {Pace, 1.41f},
             {Teeth, .27f}});
        add("Crane Trombone", "Sandhill Crane", "Brass", "Warm Grainy", "/ ah ow",
            "An open crane call rounds off slowly. Bend between neighbouring notes.",
            {.045f, .55f, .79f, .22f}, {.55f, .54f, .64f, .11f}, {.79f, .86f, .71f, 7, 12, 5.1f},
            {{Effort, 1.2f},
             {Length, 1.23f},
             {Gape, .67f},
             {Roughness, .23f},
             {Pace, 1.22f},
             {Stretch, .36f},
             {SpeechMix, .47f},
             {Sac, .3f}});
        add("Bayou Tuba", "Alligator", "Brass", "Dark Bass", "/ ao uh",
            "A heavy alligator bellow with a wide opening. Try short downbeats against higher chords.",
            {.038f, .42f, .58f, .24f}, {.27f, .69f, .6f, .105f}, {.70f, .82f, .82f, 5, 7, 3.34f},
            {{Register, -12},
             {Length, 1.48f},
             {Material, .87f},
             {Gape, .77f},
             {Stretch, .24f},
             {Effort, 1.21f},
             {Roughness, .25f},
             {Pace, .82f},
             {Teeth, .95f}});

        add("Cuckoo Marimba", "Common Cuckoo", "Mallets", "Warm Short", "/ ow uw",
            "A wooden knock turns into a soft two-part coo. Play alternating fourths and fifths.",
            {.003f, .54f, .29f, .23f}, {.37f, .59f, .58f, .02f}, {.67f, .73f, .83f, 4, 6, 5.05f},
            {{Length, 1.17f},
             {Gape, .41f},
             {Material, .65f},
             {Throat, .64f},
             {Resonance, .71f},
             {Pace, 2.24f}});
        add("Loon Vibraphone", "Tremolo Loon", "Mallets", "Clear Evolving", "/ oe iy",
            "A metallic strike trails into a rippling loon call. Use the pedal to connect a chord.",
            {.005f, 1.97f, .42f, .79f}, {.59f, .39f, .49f, .038f}, {.74f, .86f, .77f, 6, 14, 3.62f},
            {{Stretch, .64f},
             {Material, .31f},
             {Resonance, .72f},
             {Twin, .16f},
             {Interval, 12},
             {Pace, 1.24f},
             {Sac, .29f}});
        add("Acorn Kalimba", "Ground Squirrel", "Mallets", "Bright Plucked Short", "/ ih ax",
            "Short tongue travel gives each pluck a flick. Try quick interlocking patterns.",
            {.002f, .63f, .3f, .27f}, {.65f, .41f, .62f, .032f}, {.73f, .76f, .78f, 6, 11, 7.18f},
            {{Pace, 2.4f},
             {Length, .81f},
             {Stretch, .68f},
             {Tongue, .63f},
             {SpeechMix, .61f},
             {Teeth, .88f}});
        add("Glass Bells", "Spotted Bat", "Mallets", "Bright Clear", "/ yy iy",
            "Two sonar voices a twelfth apart drift as the bright strike softens.",
            {.003f, 1.88f, .35f, 1.09f}, {.72f, .27f, .46f, .017f}, {.71f, .77f, .81f, 5, 9, 7.63f},
            {{Length, .79f},
             {Material, .27f},
             {Stretch, .78f},
             {Gape, .35f},
             {Resonance, .77f},
             {Teeth, .69f},
             {Pace, 1.71f}},
            {"Porpoise", 19, .24f, .85f});

        // Explorations. The script gives each note an internal rhythm. Leave the
        // last vowel open so the player decides how long the final colour lasts.
        collection = 1;
        add("Willow Spark", "Poorwill", "Leads", "Bright Airy", "/ w ei",
            "A wing chirp glints above a rising whistle. Try a winding, single-note line.",
            {.019f, .73f, .66f, .44f}, {.64f, .34f, .46f, .21f}, {.81f, .93f, .62f, 9, 18, 6.52f},
            {{Pace, 1.7f}, {SpeechMix, .83f}, {Length, .91f}, {Blend, .22f}, {Membrane, .64f}, {Beak, .74f}},
            {"Field Cricket", 19, .21f, .81f});
        add("Kelp Lantern", "Orca", "Leads", "Clear Evolving", "/ iy w aw",
            "Two changes of mouth shape turn a thin beam into a hollow, wavering note.",
            {.026f, .85f, .8f, .36f}, {.57f, .56f, .52f, .065f}, {.89f, 1.02f, .59f, 11, 17, 3.29f},
            {{Pace, 1.31f},
             {SpeechMix, .92f},
             {Length, 1.06f},
             {Resonance, .78f},
             {Sac, .74f},
             {Membrane, .43f},
             {Teeth, .68f}});
        add("Persimmon", "American Crow", "Leads", "Warm Grainy", "/ ae l uh",
            "A toothed crow rolls a raspy vowel under its tongue and lets out a soft croak.",
            {.016f, .55f, .59f, .18f}, {.6f, .58f, .61f, .12f}, {.86f, .91f, .64f, 9, 15, 5.22f},
            {{Pace, 1.85f},
             {SpeechMix, .79f},
             {Grit, .49f},
             {Roughness, .36f},
             {Gape, .58f},
             {Nose, .19f},
             {Beak, .83f},
             {Teeth, .57f}});
        add("Thorn Blossom", "Crowned Sparrow", "Leads", "Bright Sustained", "/ tr ay",
            "A tongue flick behind a toothed beak opens into paired valves a fifth apart.",
            {.022f, .89f, .68f, .28f}, {.67f, .3f, .57f, .14f}, {.86f, .95f, .63f, 8, 18, 7.18f},
            {{Pace, 2.05f},
             {SpeechMix, .89f},
             {Length, .82f},
             {Twin, .27f},
             {Interval, 7},
             {Teeth, .63f},
             {Beak, .94f},
             {Membrane, .44f}});

        add("Countercurrent", "Humpback", "Pads", "Dark Evolving", "/ uw ng aa w ow",
            "A deep call carries a tiny bird one octave higher. Hold a chord through the swell.",
            {.53f, 2.75f, .81f, 1.5f}, {.34f, .65f, .45f, .19f}, {.77f, .95f, .74f, 7, 11, 2.81f},
            {{Pace, .63f},
             {SpeechMix, .88f},
             {Length, 1.31f},
             {Material, .85f},
             {Blend, .31f},
             {Teeth, 0},
             {Beak, .32f},
             {Sac, .83f}},
            {"Yellow-rumped Warbler", 12, .39f, .92f});
        add("Rain on Bark", "Green Treefrog", "Pads", "Warm Evolving", "/ oe r ih l ao",
            "A frog's throat sac swells behind a nasal pulse. Layer sustained notes a beat apart.",
            {.31f, 1.78f, .65f, 1.12f}, {.52f, .66f, .52f, .18f}, {.89f, 1.08f, .66f, 8, 14, 4.14f},
            {{Pace, .82f},
             {SpeechMix, .84f},
             {Nose, .32f},
             {Length, 1.08f},
             {Throat, .59f},
             {Resonance, .81f},
             {Sac, .96f},
             {Teeth, .05f},
             {Membrane, .4f}});
        add("Moss Bed", "Purring Cat", "Pads", "Dark Grainy Sustained", "/ m uh w uw",
            "A coo cushions slow changes in the purr. Use low, widely spaced chords.",
            {.64f, 3.26f, .88f, 1.62f}, {.24f, .62f, .49f, .16f}, {.84f, .92f, .73f, 8, 10, 3.47f},
            {{Pace, .49f},
             {SpeechMix, .75f},
             {Gape, .39f},
             {Length, 1.29f},
             {Material, .91f},
             {Roughness, .32f},
             {Teeth, .42f},
             {Sac, .68f}},
            {"Mourning Dove", 0, .6f, .94f});
        add("Paper Wings", "Grasshopper", "Pads", "Airy Evolving", "/ h iy oe ay",
            "Breath and fine wing grain drift together in unison, slowly changing vowel.",
            {.41f, 2.1f, .69f, 1.34f}, {.57f, .35f, .38f, .31f}, {.79f, .93f, .77f, 9, 10, 6.04f},
            {{Pace, .57f},
             {SpeechMix, .73f},
             {Length, .93f},
             {Grit, .64f},
             {Roughness, .34f},
             {Blend, .21f},
             {Teeth, 0},
             {Membrane, .96f},
             {Sac, .36f}},
            {"House Cat", 0, .68f, .91f});

        add("Dew Skip", "Porpoise", "Pulses", "Short Clear", "/ ih tap ih",
            "A quick tongue contact splits each key into two drops. Play syncopated chords.",
            {.003f, .46f, .34f, .18f}, {.59f, .3f, .53f, .043f}, {.82f, .89f, .68f, 7, 12, 6.49f},
            {{Pace, 1.83f},
             {SpeechMix, .96f},
             {Tongue, .59f},
             {Grit, .36f},
             {Length, .83f},
             {Teeth, .83f},
             {Sac, .58f}});
        add("Ember Count", "Cicada", "Pulses", "Bright Grainy Short", "/ ax k ax k eh",
            "A pair of tongue closures breaks the buzz into three sparks. Vary the pace.",
            {.008f, .82f, .36f, .24f}, {.68f, .45f, .59f, .09f}, {.87f, .91f, .67f, 9, 11, 7.8f},
            {{Pace, 1.76f},
             {SpeechMix, .98f},
             {Roughness, .31f},
             {Grit, .56f},
             {Material, .4f},
             {Teeth, 0},
             {Membrane, .91f},
             {Beak, .61f}});
        add("Spring Tide", "River Otter", "Pulses", "Warm Plucked", "/ ax _ ow",
            "A breath of silence before a second, rounder pluck. Hold through the gap.",
            {.004f, 1.15f, .43f, .41f}, {.48f, .52f, .53f, .087f}, {.79f, .92f, .72f, 8, 12, 4.93f},
            {{Pace, 1.19f},
             {SpeechMix, .89f},
             {Length, 1.13f},
             {Throat, .66f},
             {Blend, .28f},
             {Resonance, .69f},
             {Sac, .55f},
             {Beak, .37f}},
            {"Common Cuckoo", 12, .28f, .71f});
        add("Silk Knot", "Field Cricket", "Pulses", "Bright Evolving", "/ iy q ih tap uw",
            "The glottis closes, then the tongue taps. A clear high thread hangs in the air.",
            {.009f, 1.17f, .36f, .58f}, {.61f, .34f, .51f, .105f}, {.85f, 1.04f, .63f, 10, 13, 6.77f},
            {{Pace, 1.59f},
             {SpeechMix, .94f},
             {Grit, .39f},
             {Gape, .42f},
             {Length, .86f},
             {Teeth, .31f},
             {Membrane, .79f},
             {Sac, .65f}});

        add("Silt Pocket", "Pig Frog", "Bass", "Dark Short Bass", "/ uh ow",
            "A low frog thump gives way to a hollow pulse. Try fast repeated roots and octaves.",
            {.003f, .59f, .34f, .14f}, {.29f, .67f, .67f, .057f}, {.78f, .89f, .76f, 6, 8, 3.4f},
            {{Register, -12},
             {Length, 1.34f},
             {Gape, .47f},
             {Material, .73f},
             {Stretch, .28f},
             {Effort, 1.22f},
             {Resonance, .76f},
             {Roughness, .23f},
             {Pace, 1.87f},
             {Sac, .94f},
             {Teeth, .04f}});
        add("Black Honey", "Bumblebee", "Bass", "Warm Grainy Bass", "/ v ow",
            "A fine buzz passes through the teeth over a low unison growl. Leave gaps between accents.",
            {.018f, .56f, .61f, .17f}, {.47f, .5f, .56f, .11f}, {.82f, .99f, .71f, 7, 9, 5.84f},
            {{Register, -12},
             {Pace, 2.14f},
             {SpeechMix, .81f},
             {Grit, .54f},
             {Roughness, .29f},
             {Length, 1.17f},
             {Effort, 1.14f},
             {Blend, .28f},
             {Teeth, .82f},
             {Membrane, .98f},
             {Sac, .51f}},
            {"Bison", 0, .59f, .39f});
        add("Root Network", "Bullfrog", "Bass", "Dark Evolving Bass", "/ ao ng ay",
            "A beaked frog's call closes to a hum and opens wide again. Play long pedal tones.",
            {.063f, 1.45f, .75f, .46f}, {.36f, .68f, .58f, .15f}, {.85f, 1.06f, .67f, 8, 11, 2.36f},
            {{Register, -12},
             {Pace, .91f},
             {SpeechMix, .91f},
             {Length, 1.32f},
             {Nose, .26f},
             {Material, .81f},
             {Resonance, .81f},
             {Sac, .9f},
             {Teeth, .1f},
             {Beak, .54f}});
        add("Ink Drop", "Raven", "Bass", "Plucked Grainy Bass", "/ eh ow",
            "A dry croak dives into a rounded pluck. Try a sparse line against the kick.",
            {.004f, .86f, .39f, .2f}, {.52f, .59f, .63f, .07f}, {.82f, .93f, .66f, 9, 11, 4.76f},
            {{Register, -12},
             {Pace, 2.32f},
             {SpeechMix, .67f},
             {Length, 1.21f},
             {Roughness, .31f},
             {Twin, .22f},
             {Interval, 12},
             {Stretch, .49f},
             {Sac, .63f},
             {Beak, .71f},
             {Membrane, .66f}});

        add("Salt Halo", "Bottlenose", "Textures", "Airy Clear Evolving", "/ f uw y iy",
            "A dental hiss opens into whistles a fifth apart through a shared beak.",
            {.27f, 2.54f, .68f, 1.21f}, {.61f, .3f, .39f, .32f}, {.78f, 1.01f, .71f, 8, 14, 3.18f},
            {{Pace, .64f},
             {SpeechMix, .86f},
             {Grit, .63f},
             {Gape, .34f},
             {Resonance, .72f},
             {Teeth, .84f},
             {Beak, .58f},
             {Sac, .68f},
             {Membrane, .42f}},
            {"Chickadee", 7, .41f, .98f});
        add("Burr and Bloom", "Raven", "Textures", "Grainy Evolving", "/ tr aa zh oe",
            "A toothed raven trills and hisses into a throat sac. Hold to hear its membrane flex.",
            {.085f, 1.73f, .61f, .76f}, {.49f, .57f, .61f, .21f}, {.96f, 1.08f, .55f, 11, 18, 4.3f},
            {{Pace, .87f},
             {SpeechMix, .93f},
             {Grit, .68f},
             {Roughness, .4f},
             {Material, .83f},
             {Teeth, .89f},
             {Beak, .86f},
             {Sac, .72f},
             {Membrane, .83f}});
        add("Polar Night", "Humpback Song", "Textures", "Dark Airy Sustained", "/ air w ow m uw",
            "An audible breath precedes two slow-moving octaves. Enter a little before the beat.",
            {.36f, 2.89f, .84f, 1.72f}, {.27f, .63f, .4f, .33f}, {.82f, 1.02f, .75f, 8, 9, 2.67f},
            {{Pace, .58f},
             {SpeechMix, .94f},
             {Length, 1.4f},
             {Grit, .48f},
             {Material, .88f},
             {Blend, .42f},
             {Teeth, 0},
             {Sac, .97f},
             {Membrane, .33f}},
            {"Great Horned Owl", 12, .48f, .91f});
        add("Seed Flight", "Yellow-rumped Warbler", "Textures", "Bright Plucked", "/ ih l ei",
            "A seed of sound opens into a fluttering warble. Scatter high notes over a bass line.",
            {.011f, 1.03f, .41f, .74f}, {.69f, .26f, .49f, .17f}, {.91f, .97f, .61f, 9, 21, 7.34f},
            {{Pace, 1.78f},
             {SpeechMix, .84f},
             {Length, .78f},
             {Stretch, .68f},
             {Resonance, .74f},
             {Membrane, .73f}});

        add("Velvet Throat", "Human", "Voices", "Warm Sustained", "/ m aa l ow",
            "A hum opens into a broad vowel. The wolf doubles the tune in a soft unison.",
            {.094f, 1.41f, .8f, .57f}, {.44f, .54f, .52f, .14f}, {.82f, .96f, .7f, 8, 16, 4.97f},
            {{Pace, .95f}, {SpeechMix, .98f}, {Length, 1.07f}, {Nose, .16f}, {Gape, .63f}, {Teeth, .55f}},
            {"Timber Wolf", 0, .46f, .84f});
        add("Glass Alphabet", "Spotted Bat", "Voices", "Clear Evolving", "/ z iy n oe l yy",
            "A bat with a toothed beak shapes each high vowel around a different consonant.",
            {.037f, .91f, .71f, .46f}, {.63f, .31f, .45f, .16f}, {.88f, 1.08f, .62f, 9, 18, 5.77f},
            {{Pace, 1.18f},
             {SpeechMix, 1},
             {Length, .86f},
             {Grit, .52f},
             {Tongue, .59f},
             {Teeth, .96f},
             {Beak, .43f},
             {Sac, .62f},
             {Membrane, .74f}});
        add("Feral Vowels", "Coyote", "Voices", "Warm Evolving", "/ y ae r aw ng uw",
            "A wide cry narrows into a whistle. Pull on the pitch wheel as it changes shape.",
            {.045f, .83f, .75f, .38f}, {.54f, .49f, .55f, .18f}, {.94f, 1.11f, .54f, 11, 23, 6.14f},
            {{Pace, 1.33f},
             {SpeechMix, .96f},
             {Nose, .18f},
             {Gape, .66f},
             {Roughness, .23f},
             {Teeth, .83f},
             {Sac, .47f}});
        add("Last Light", "Mourning Dove", "Voices", "Airy Sustained", "/ h ow m ey n",
            "Two voices hold the last vowel together. Lift the key to hear the closing hum.",
            {.19f, 1.96f, .84f, .67f}, {.39f, .48f, .42f, .27f}, {.81f, .97f, .71f, 7, 15, 4.19f},
            {{Pace, .82f},
             {SpeechMix, 1},
             {Nose, .12f},
             {Length, 1.04f},
             {Grit, .48f},
             {Blend, .32f},
             {Teeth, .46f},
             {Beak, .56f},
             {Sac, .49f}},
            {"Human", 12, .49f, .85f});

        return all;
    }();
    return sounds;
}
} // namespace fauna
