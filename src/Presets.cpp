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
                       const char* script, const char* description, Envelope env, Tone tone,
                       std::initializer_list<Adjustment> edits, PartnerVoice partner = {})
        {
            // A stationary pitch centre and little inflection suit chords. Bring back
            // breath movement, vibrato and tongue travel selectively for each player.
            auto p = defaults();
            p[Species] = float(profile(voice));
            p[Attack] = env.attack;
            p[Decay] = env.decay;
            p[Sustain] = env.sustain;
            p[Tail] = env.release;
            p[Colour] = tone.colour;
            p[Body] = tone.body;
            p[Closure] = tone.closure;
            p[Air] = tone.breath;
            p[Twin] = p[Vibrato] = p[Drift] = 0;
            p[Depth] = .15f;
            p[Focus] = 1;
            p[Feeling] = .12f;
            p[SpeechMix] = .36f;
            p[Roughness] = .06f;
            p[Grit] = .14f;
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
            "A bright strike softens into a clear, ringing tone. Try broken chords with the pedal down.",
            {.003f, 4.8f, 0, .32f}, {.63f, .51f, .61f, .025f},
            {{Twin, .24f},
             {Interval, 0},
             {Pace, 2.32f},
             {Stretch, .57f},
             {Material, .49f},
             {Effort, 1.12f},
             {Length, 1.21f},
             {SpeechMix, .29f},
             {Resonance, .65f}});
        add("Felt Upright", "Mourning Dove", "Keys", "Dark Warm", "/ uh",
            "A soft coo with a short damper release. Play quiet close chords around middle C.",
            {.008f, 3.1f, 0, .19f}, {.28f, .61f, .41f, .08f},
            {{Gape, .39f}, {Throat, .62f}, {Material, .82f}, {Length, 1.23f}, {Drift, 1.3f}});
        add("Chickadee Celesta", "Chickadee", "Keys", "Bright Clear", "/ iy",
            "A small, bright strike with a faint upper fifth. Leave space between high notes.",
            {.004f, 2.25f, 0, .59f}, {.74f, .23f, .56f, .025f},
            {{Twin, .19f}, {Interval, 19}, {Length, .76f}, {Stretch, .65f}, {Gape, .34f}});
        add("Lake Organ", "Spotted Owl", "Keys", "Clear Sustained", "/ ow",
            "A quiet octave of loon above a steady owl tone. Hold a low note under moving chords.",
            {.023f, .38f, .96f, .13f}, {.41f, .35f, .48f, .065f},
            {{Gape, .45f}, {Throat, .68f}, {Feeling, .05f}, {Resonance, .68f}},
            {"Common Loon", 12, .32f, .52f});

        // Plucked strings. Different opening vowels shape the transient before the decay.
        add("Nylon Guitar", "River Otter", "Strings", "Warm Plucked", "/ eh uh",
            "A bright fingertip attack folds into a round vowel. Alternate low and high strings.",
            {.005f, 2.65f, 0, .27f}, {.46f, .49f, .53f, .052f},
            {{Pace, 2.25f}, {SpeechMix, .53f}, {Tongue, .62f}, {Length, 1.08f}, {Gape, .47f}});
        add("Dolphin Harp", "Bottlenose", "Strings", "Clear Plucked", "/ uw",
            "A whistle with a long, even fall. Let open arpeggios overlap.", {.006f, 4.3f, 0, 1.21f},
            {.54f, .29f, .44f, .04f},
            {{Gape, .31f}, {Throat, .67f}, {Stretch, .66f}, {Resonance, .73f}, {Drift, 1}});
        add("Pizzicato Bass", "Bison", "Strings", "Dark Plucked Bass", "/ ax ao",
            "A woody attack and a low, damped body. Try a walking line with short gaps.",
            {.005f, 1.46f, 0, .21f}, {.35f, .68f, .65f, .055f},
            {{Register, -12}, {Pace, 2.4f}, {Length, 1.26f}, {Material, .75f}, {Roughness, .18f}});
        add("Prairie Mandolin", "Coyote", "Strings", "Bright Plucked Short", "/ ih",
            "Two voices at the same pitch give repeated notes a little shimmer.", {.002f, 1.08f, 0, .17f},
            {.71f, .34f, .62f, .035f},
            {{Length, .86f}, {Drift, 2}, {Stretch, .72f}, {Material, .31f}, {Gape, .65f}},
            {"Killdeer", 0, .45f, .78f});

        // Bowed strings. Move from a fast, tensile attack to heavy, pliant folds.
        add("Catgut Violin", "House Cat", "Strings", "Bright Sustained", "/ eh",
            "A lively upper register with a quick, narrow vibrato. Lean into the wheel on long notes.",
            {.055f, .68f, .82f, .28f}, {.69f, .43f, .59f, .12f},
            {{Vibrato, 16},
             {Speed, 6.25f},
             {Feeling, .42f},
             {Roughness, .19f},
             {Stretch, .71f},
             {Length, .88f},
             {Focus, .94f},
             {Drift, 2.2f}});
        add("Woodland Viola", "Grey Wolf", "Strings", "Warm Grainy Sustained", "/ ah",
            "A little bow grain under a broad vowel. Play legato in the middle register.",
            {.083f, .54f, .78f, .37f}, {.51f, .56f, .56f, .145f},
            {{Vibrato, 13},
             {Speed, 5.43f},
             {Roughness, .28f},
             {Feeling, .39f},
             {Throat, .56f},
             {Grit, .32f},
             {Drift, 2.8f},
             {Focus, .92f}});
        add("Timber Cello", "Timber Wolf", "Strings", "Warm Sustained", "/ ao",
            "A low howl with a slow bow and gentle vibrato. Shape a melody above a held fifth.",
            {.116f, .91f, .84f, .44f}, {.42f, .65f, .54f, .088f},
            {{Register, -12},
             {Vibrato, 18},
             {Speed, 4.83f},
             {Feeling, .49f},
             {Length, 1.19f},
             {Material, .8f},
             {Gape, .63f},
             {Roughness, .19f},
             {Focus, .94f},
             {Drift, 3}});
        add("Bowed Bass", "Humpback Song", "Strings", "Dark Sustained Bass", "/ ow",
            "A long airway gives the bow a deep centre. Let the low note settle before changing.",
            {.163f, 1.2f, .72f, .52f}, {.26f, .66f, .62f, .09f},
            {{Register, -12},
             {Stretch, .26f},
             {Length, 1.39f},
             {Roughness, .23f},
             {Material, .88f},
             {Throat, .73f},
             {Vibrato, 6},
             {Speed, 3.72f},
             {Feeling, .27f}});

        add("Silver Flute", "Common Loon", "Winds", "Airy Clear Sustained", "/ uw",
            "Light breath over a narrow opening. Play connected notes above middle C.",
            {.039f, .4f, .9f, .19f}, {.58f, .25f, .37f, .238f},
            {{Vibrato, 9},
             {Speed, 5.14f},
             {Gape, .31f},
             {Length, .83f},
             {Feeling, .31f},
             {Drift, 2.4f},
             {Focus, .94f},
             {SpeechMix, .57f}});
        add("Marsh Oboe", "Canada Goose", "Winds", "Bright Grainy", "/ ey",
            "Nasal colour with a little air at the edge. Try short, accented phrases.",
            {.032f, .36f, .76f, .15f}, {.69f, .48f, .66f, .114f},
            {{Nose, .38f},
             {Tongue, .7f},
             {Gape, .36f},
             {Material, .32f},
             {Stretch, .68f},
             {Vibrato, 11},
             {Speed, 5.82f},
             {Roughness, .17f},
             {Feeling, .34f}});
        add("Hollow Clarinet", "Great Horned Owl", "Winds", "Warm Clear Sustained", "/ oe",
            "A rounded hoot with a firm seal. Connect low notes and lift into the top octave.",
            {.028f, .48f, .87f, .18f}, {.38f, .51f, .58f, .086f},
            {{Length, 1.18f},
             {Gape, .38f},
             {Throat, .71f},
             {Resonance, .74f},
             {Feeling, .27f},
             {Vibrato, 4},
             {Speed, 5.6f},
             {Drift, 2}});
        add("Pond Bassoon", "Bullfrog", "Winds", "Dark Grainy Bass", "/ er",
            "Reedy pressure in a long tract. Alternate detached low notes with smooth replies.",
            {.025f, .49f, .7f, .16f}, {.43f, .61f, .64f, .091f},
            {{Register, -12},
             {Length, 1.31f},
             {Nose, .24f},
             {Throat, .65f},
             {Roughness, .27f},
             {Gape, .41f},
             {Material, .47f},
             {Vibrato, 6},
             {Feeling, .32f}});

        add("Valley Horn", "Bull Elk", "Brass", "Warm Sustained", "/ w ao",
            "A rounded entrance unfolds into the elk's bugle. Give each note time to bloom.",
            {.095f, .91f, .85f, .38f}, {.43f, .58f, .56f, .087f},
            {{Pace, 1.61f},
             {Effort, 1.13f},
             {Gape, .61f},
             {Vibrato, 5},
             {Feeling, .36f},
             {Length, 1.13f},
             {Resonance, .71f},
             {SpeechMix, .54f}});
        add("Savanna Trumpet", "Elephant", "Brass", "Bright Clear", "/ ae",
            "A quick, high-pressure entrance. Use velocity to bring out the bright edge.",
            {.014f, .31f, .73f, .16f}, {.77f, .47f, .69f, .073f},
            {{Effort, 1.31f},
             {Length, .88f},
             {Gape, .72f},
             {Material, .36f},
             {Stretch, .74f},
             {Vibrato, 7},
             {Speed, 5.9f},
             {Feeling, .24f},
             {Roughness, .14f}});
        add("Crane Trombone", "Sandhill Crane", "Brass", "Warm Grainy", "/ ah ow",
            "An open attack rounds off slowly. Use the pitch wheel between neighbouring notes.",
            {.045f, .55f, .79f, .22f}, {.55f, .54f, .64f, .11f},
            {{Effort, 1.2f},
             {Length, 1.23f},
             {Gape, .67f},
             {Roughness, .23f},
             {Pace, 1.59f},
             {Stretch, .36f},
             {Feeling, .38f},
             {SpeechMix, .47f},
             {Vibrato, 5}});
        add("Bayou Tuba", "Alligator", "Brass", "Dark Bass", "/ ao",
            "A heavy air column and a wide opening. Try short downbeats against higher chords.",
            {.038f, .42f, .58f, .24f}, {.27f, .69f, .6f, .105f},
            {{Register, -12},
             {Length, 1.48f},
             {Material, .87f},
             {Gape, .77f},
             {Stretch, .24f},
             {Effort, 1.21f},
             {Feeling, .23f},
             {Roughness, .25f}});

        add("Cuckoo Marimba", "Common Cuckoo", "Mallets", "Warm Short", "/ ow",
            "A rounded wooden knock. Play alternating fourths and fifths in the lower half.",
            {.003f, .73f, 0, .23f}, {.37f, .59f, .58f, .02f},
            {{Length, 1.17f}, {Gape, .41f}, {Material, .65f}, {Throat, .64f}, {Resonance, .71f}});
        add("Loon Vibraphone", "Tremolo Loon", "Mallets", "Clear Evolving", "/ oe",
            "A long metallic fall with a slow pitch ripple. Use the pedal to connect a chord.",
            {.005f, 4.2f, 0, .79f}, {.59f, .39f, .49f, .038f},
            {{Vibrato, 9},
             {Speed, 3.62f},
             {Stretch, .64f},
             {Material, .31f},
             {Resonance, .72f},
             {Twin, .16f},
             {Interval, 12}});
        add("Acorn Kalimba", "Ground Squirrel", "Mallets", "Bright Plucked Short", "/ ih ax",
            "Short tongue travel gives each pluck a flick. Try quick interlocking patterns.",
            {.002f, .94f, 0, .27f}, {.65f, .41f, .62f, .032f},
            {{Pace, 2.4f}, {Length, .81f}, {Stretch, .68f}, {Tongue, .63f}, {SpeechMix, .61f}});
        add("Glass Bells", "Spotted Bat", "Mallets", "Bright Clear", "/ yy",
            "A pair of sonar voices a twelfth apart. Let each bright strike decay in full.",
            {.003f, 3.4f, 0, 1.09f}, {.72f, .27f, .46f, .017f},
            {{Length, .79f}, {Material, .27f}, {Stretch, .78f}, {Gape, .35f}, {Resonance, .77f}},
            {"Porpoise", 19, .24f, .85f});

        // Explorations. The script gives each note an internal rhythm. Leave the
        // last vowel open so the player decides how long the final colour lasts.
        collection = 1;
        add("Willow Spark", "Poorwill", "Leads", "Bright Airy", "/ w ei",
            "A wing chirp glints above a rising whistle. Try a winding, single-note line.",
            {.019f, .73f, .66f, .44f}, {.64f, .34f, .46f, .21f},
            {{Pace, 1.7f},
             {SpeechMix, .83f},
             {Length, .91f},
             {Depth, .37f},
             {Feeling, .57f},
             {Vibrato, 13},
             {Speed, 6.52f},
             {Focus, .94f},
             {Blend, .22f}},
            {"Field Cricket", 19, .21f, .81f});
        add("Kelp Lantern", "Orca", "Leads", "Clear Evolving", "/ iy w aw",
            "Two changes of mouth shape turn a thin beam into a hollow, wavering note.",
            {.026f, .85f, .8f, .36f}, {.57f, .56f, .52f, .065f},
            {{Pace, 1.31f},
             {SpeechMix, .92f},
             {Length, 1.06f},
             {Depth, .5f},
             {Feeling, .61f},
             {Vibrato, 16},
             {Speed, 3.29f},
             {Drift, 4},
             {Resonance, .78f},
             {Focus, .9f}});
        add("Persimmon", "American Crow", "Leads", "Warm Grainy", "/ ae l uh",
            "A tart, raspy opening melts into a soft centre as the tongue lifts.", {.016f, .55f, .59f, .18f},
            {.6f, .58f, .61f, .12f},
            {{Pace, 1.85f},
             {SpeechMix, .79f},
             {Grit, .49f},
             {Roughness, .36f},
             {Gape, .58f},
             {Nose, .19f},
             {Depth, .48f},
             {Feeling, .63f},
             {Vibrato, 9},
             {Focus, .93f}});
        add("Thorn Blossom", "Crowned Sparrow", "Leads", "Bright Sustained", "/ tr ay",
            "A flick of tongue opens into paired valves a fifth apart. Play over a drone.",
            {.022f, .89f, .68f, .28f}, {.67f, .3f, .57f, .14f},
            {{Pace, 2.05f},
             {SpeechMix, .89f},
             {Length, .82f},
             {Twin, .27f},
             {Interval, 7},
             {Depth, .46f},
             {Feeling, .58f},
             {Vibrato, 14},
             {Speed, 7.18f},
             {Focus, .94f}});

        add("Countercurrent", "Humpback", "Pads", "Dark Evolving", "/ uw ng aa w ow",
            "A deep call carries a tiny bird one octave higher. Hold a chord through the swell.",
            {.53f, 2.75f, .81f, 1.5f}, {.34f, .65f, .45f, .19f},
            {{Pace, .63f},
             {SpeechMix, .88f},
             {Length, 1.31f},
             {Material, .85f},
             {Blend, .31f},
             {Depth, .58f},
             {Feeling, .69f},
             {Drift, 4},
             {Vibrato, 7},
             {Speed, 2.81f},
             {Focus, .96f}},
            {"Yellow-rumped Warbler", 12, .39f, .92f});
        add("Rain on Bark", "Green Treefrog", "Pads", "Warm Evolving", "/ oe r ih l ao",
            "A nasal pulse moves from front to back. Layer sustained notes a beat apart.",
            {.31f, 1.78f, .65f, 1.12f}, {.52f, .66f, .52f, .18f},
            {{Pace, .82f},
             {SpeechMix, .84f},
             {Nose, .32f},
             {Length, 1.08f},
             {Throat, .59f},
             {Depth, .73f},
             {Feeling, .74f},
             {Resonance, .81f},
             {Vibrato, 8},
             {Speed, 4.14f},
             {Focus, .96f}});
        add("Moss Bed", "Purring Cat", "Pads", "Dark Grainy Sustained", "/ m uh w uw",
            "A coo cushions slow changes in the purr. Use low, widely spaced chords.",
            {.64f, 3.26f, .88f, 1.62f}, {.24f, .62f, .49f, .16f},
            {{Pace, .49f},
             {SpeechMix, .75f},
             {Gape, .39f},
             {Length, 1.29f},
             {Material, .91f},
             {Roughness, .32f},
             {Depth, .72f},
             {Feeling, .7f},
             {Drift, 5},
             {Focus, .96f}},
            {"Mourning Dove", 0, .6f, .94f});
        add("Paper Wings", "Grasshopper", "Pads", "Airy Evolving", "/ h iy oe ay",
            "Breath and fine wing grain drift together in unison, slowly changing vowel.",
            {.41f, 2.1f, .69f, 1.34f}, {.57f, .35f, .38f, .31f},
            {{Pace, .57f},
             {SpeechMix, .73f},
             {Length, .93f},
             {Grit, .64f},
             {Roughness, .34f},
             {Depth, .58f},
             {Feeling, .64f},
             {Blend, .21f},
             {Drift, 6},
             {Focus, .97f}},
            {"House Cat", 0, .68f, .91f});

        add("Dew Skip", "Porpoise", "Pulses", "Short Clear", "/ ih tap ih",
            "A quick tongue contact splits each key into two drops. Play syncopated chords.",
            {.003f, .62f, 0, .18f}, {.59f, .3f, .53f, .043f},
            {{Pace, 1.83f},
             {SpeechMix, .96f},
             {Tongue, .59f},
             {Grit, .36f},
             {Length, .83f},
             {Depth, .31f},
             {Feeling, .41f}});
        add("Ember Count", "Cicada", "Pulses", "Bright Grainy Short", "/ ax k ax k eh",
            "A pair of tongue closures breaks the buzz into three sparks. Vary the pace.",
            {.008f, 1.09f, 0, .24f}, {.68f, .45f, .59f, .09f},
            {{Pace, 1.76f},
             {SpeechMix, .98f},
             {Roughness, .31f},
             {Grit, .56f},
             {Material, .4f},
             {Depth, .59f},
             {Feeling, .72f},
             {Focus, .96f}});
        add("Spring Tide", "River Otter", "Pulses", "Warm Plucked", "/ ax _ ow",
            "A breath of silence before a second, rounder pluck. Hold through the gap.",
            {.004f, 1.87f, 0, .41f}, {.48f, .52f, .53f, .087f},
            {{Pace, 1.19f},
             {SpeechMix, .89f},
             {Length, 1.13f},
             {Throat, .66f},
             {Feeling, .52f},
             {Depth, .36f},
             {Blend, .28f},
             {Resonance, .69f}},
            {"Common Cuckoo", 12, .28f, .71f});
        add("Silk Knot", "Field Cricket", "Pulses", "Bright Evolving", "/ iy q ih tap uw",
            "The glottis closes, then the tongue taps. A clear high thread hangs in the air.",
            {.009f, 1.17f, .36f, .58f}, {.61f, .34f, .51f, .105f},
            {{Pace, 1.59f},
             {SpeechMix, .94f},
             {Grit, .39f},
             {Gape, .42f},
             {Length, .86f},
             {Depth, .67f},
             {Feeling, .72f},
             {Vibrato, 8},
             {Speed, 6.77f},
             {Focus, .95f}});

        add("Silt Pocket", "Pig Frog", "Bass", "Dark Short Bass", "/ uh",
            "A compact low thump with a hollow middle. Try fast repeated roots and octaves.",
            {.003f, .82f, 0, .14f}, {.29f, .67f, .67f, .057f},
            {{Register, -12},
             {Length, 1.34f},
             {Gape, .47f},
             {Material, .73f},
             {Stretch, .28f},
             {Effort, 1.22f},
             {Resonance, .76f},
             {Roughness, .23f}});
        add("Black Honey", "Bumblebee", "Bass", "Warm Grainy Bass", "/ v ow",
            "A fine buzz over a low unison growl. Leave a small gap between accented notes.",
            {.018f, .56f, .61f, .17f}, {.47f, .5f, .56f, .11f},
            {{Register, -12},
             {Pace, 2.14f},
             {SpeechMix, .81f},
             {Grit, .54f},
             {Roughness, .29f},
             {Depth, .4f},
             {Feeling, .55f},
             {Length, 1.17f},
             {Effort, 1.14f},
             {Blend, .28f}},
            {"Bison", 0, .59f, .39f});
        add("Root Network", "Bullfrog", "Bass", "Dark Evolving Bass", "/ ao ng ay",
            "The low vowel closes to a hum and opens wide again. Play long pedal tones.",
            {.063f, 1.45f, .75f, .46f}, {.36f, .68f, .58f, .15f},
            {{Register, -12},
             {Pace, .91f},
             {SpeechMix, .91f},
             {Length, 1.32f},
             {Nose, .26f},
             {Material, .81f},
             {Resonance, .81f},
             {Depth, .62f},
             {Feeling, .61f},
             {Vibrato, 5},
             {Speed, 2.36f}});
        add("Ink Drop", "Raven", "Bass", "Plucked Grainy Bass", "/ eh ow",
            "A dry croak dives into a rounded pluck. Try a sparse line against the kick.",
            {.004f, 1.36f, 0, .2f}, {.52f, .59f, .63f, .07f},
            {{Register, -12},
             {Pace, 2.32f},
             {SpeechMix, .67f},
             {Length, 1.21f},
             {Roughness, .31f},
             {Depth, .29f},
             {Feeling, .6f},
             {Twin, .22f},
             {Interval, 12},
             {Stretch, .49f}});

        add("Salt Halo", "Bottlenose", "Textures", "Airy Clear Evolving", "/ f uw y iy",
            "Two whistles spread into a bright fifth above a fine stream of air.", {.27f, 2.54f, .68f, 1.21f},
            {.61f, .3f, .39f, .32f},
            {{Pace, .64f},
             {SpeechMix, .86f},
             {Grit, .63f},
             {Gape, .34f},
             {Resonance, .72f},
             {Depth, .49f},
             {Feeling, .68f},
             {Vibrato, 11},
             {Speed, 3.18f},
             {Drift, 4},
             {Focus, .95f}},
            {"Chickadee", 7, .41f, .98f});
        add("Burr and Bloom", "Raven", "Textures", "Grainy Evolving", "/ tr aa zh oe",
            "A loose tongue and a hiss interrupt the note before it settles into a ring.",
            {.085f, 1.73f, .61f, .76f}, {.49f, .57f, .61f, .21f},
            {{Pace, .87f},
             {SpeechMix, .93f},
             {Grit, .68f},
             {Roughness, .4f},
             {Material, .83f},
             {Depth, .67f},
             {Feeling, .77f},
             {Focus, .93f},
             {Vibrato, 12},
             {Speed, 4.3f}});
        add("Polar Night", "Humpback Song", "Textures", "Dark Airy Sustained", "/ air w ow m uw",
            "An audible breath precedes two slow-moving octaves. Enter a little before the beat.",
            {.36f, 2.89f, .84f, 1.72f}, {.27f, .63f, .4f, .33f},
            {{Pace, .58f},
             {SpeechMix, .94f},
             {Length, 1.4f},
             {Grit, .48f},
             {Material, .88f},
             {Blend, .42f},
             {Depth, .81f},
             {Feeling, .77f},
             {Drift, 5},
             {Focus, .94f}},
            {"Great Horned Owl", 12, .48f, .91f});
        add("Seed Flight", "Yellow-rumped Warbler", "Textures", "Bright Plucked", "/ ih l ei",
            "A bright seed of sound unfurls and falls away. Scatter high notes over a bass line.",
            {.011f, 2.21f, 0, .74f}, {.69f, .26f, .49f, .17f},
            {{Pace, 1.78f},
             {SpeechMix, .84f},
             {Length, .78f},
             {Stretch, .68f},
             {Resonance, .74f},
             {Depth, .59f},
             {Feeling, .7f},
             {Vibrato, 16},
             {Speed, 7.34f},
             {Drift, 3},
             {Focus, .92f}});

        add("Velvet Throat", "Human", "Voices", "Warm Sustained", "/ m aa l ow",
            "A hum opens into a broad vowel. The wolf doubles the tune in a soft unison.",
            {.094f, 1.41f, .8f, .57f}, {.44f, .54f, .52f, .14f},
            {{Pace, .95f},
             {SpeechMix, .98f},
             {Length, 1.07f},
             {Nose, .16f},
             {Gape, .63f},
             {Depth, .49f},
             {Feeling, .57f},
             {Vibrato, 12},
             {Speed, 4.97f},
             {Drift, 3},
             {Focus, .94f}},
            {"Timber Wolf", 0, .46f, .84f});
        add("Glass Alphabet", "Spotted Bat", "Voices", "Clear Evolving", "/ z iy n oe l yy",
            "Thin consonants punctuate a string of high vowels. Try just one note at a time.",
            {.037f, .91f, .71f, .46f}, {.63f, .31f, .45f, .16f},
            {{Pace, 1.18f},
             {SpeechMix, 1},
             {Length, .86f},
             {Grit, .52f},
             {Tongue, .59f},
             {Depth, .68f},
             {Feeling, .6f},
             {Vibrato, 14},
             {Speed, 5.77f},
             {Focus, .9f}});
        add("Feral Vowels", "Coyote", "Voices", "Warm Evolving", "/ y ae r aw ng uw",
            "A wide cry narrows into a whistle. Pull on the pitch wheel as it changes shape.",
            {.045f, .83f, .75f, .38f}, {.54f, .49f, .55f, .18f},
            {{Pace, 1.33f},
             {SpeechMix, .96f},
             {Nose, .18f},
             {Gape, .66f},
             {Roughness, .23f},
             {Depth, .82f},
             {Feeling, .71f},
             {Vibrato, 17},
             {Speed, 6.14f},
             {Drift, 4},
             {Focus, .88f}});
        add("Last Light", "Mourning Dove", "Voices", "Airy Sustained", "/ h ow m ey n",
            "Two voices hold the last vowel together. Lift the key to hear the closing hum.",
            {.19f, 1.96f, .84f, .67f}, {.39f, .48f, .42f, .27f},
            {{Pace, .82f},
             {SpeechMix, 1},
             {Nose, .12f},
             {Length, 1.04f},
             {Grit, .48f},
             {Blend, .32f},
             {Depth, .52f},
             {Feeling, .61f},
             {Vibrato, 11},
             {Speed, 4.19f},
             {Drift, 4},
             {Focus, .94f}},
            {"Human", 12, .49f, .85f});

        return all;
    }();
    return sounds;
}
} // namespace fauna
