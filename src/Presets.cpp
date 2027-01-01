#include "Ensemble.h"
#include <stdexcept>

namespace fauna
{
namespace
{
// Each voice has a partner selected for a contrasting gesture and its own text.
// The last column is the register in semitones relative to the player's keys.
struct Study
{
    const char *scene, *line;
    int partner, tone;
};
constexpr Study studies[] = {{"Northern Lights", "Follow the moon", 17, 0},
                             {"Winter Crossing", "Across the snow", 11, -4},
                             {"Red Canyon", "I will wait for you", 23, 4},
                             {"Copper Crown", "From the valley high", 21, -5},
                             {"Rolling Thunder", "Feel the ground below", 35, -12},
                             {"Window Seat", "Let me in", 40, 3},
                             {"Soft Engine", "Stay here with me", 31, -7},
                             {"Lookout", "Watch the sky", 29, 8},
                             {"Skipping Stones", "Where the river runs", 13, 4},
                             {"Echo Chamber", "Into the dark", 36, 12},
                             {"Blue Meridian", "The sea is deep", 15, -7},
                             {"Slow Current", "Carry me home", 18, -5},
                             {"Ice Shelf", "I hear your voice", 22, -3},
                             {"Sunlit Water", "Turn around", 24, 7},
                             {"Silver Pulse", "Far away", 37, 10},
                             {"Dust Parade", "Over the plain", 3, -10},
                             {"Last Lantern", "Who can see the stars", 0, 0},
                             {"Pine Hollow", "Still I dream", 4, -8},
                             {"Mirror Lake", "Over the water", 10, 0},
                             {"Broken Reflection", "We will meet again", 2, 2},
                             {"Flyway", "The long way home", 30, 4},
                             {"Great Migration", "On the wind", 12, -2},
                             {"Black Glass", "Never let me go", 40, -3},
                             {"Ink and Rain", "Call my name", 32, 1},
                             {"Garden Aria", "Rise with the sun", 5, 9},
                             {"Golden Hour", "The morning comes", 7, 11},
                             {"Little Comet", "Faster than light", 9, 10},
                             {"Sandbar", "Run along the shore", 13, 9},
                             {"First Light", "Here we are", 16, 3},
                             {"Whistle Stop", "Sing to me", 25, 12},
                             {"Clock Tower", "Time goes by", 33, 5},
                             {"White Feather", "Peace upon the earth", 6, -1},
                             {"Swamp Song", "Down by the sea", 20, -8},
                             {"Glass Canopy", "Hear the rain", 27, 6},
                             {"Low Tide", "Under the bridge", 1, -10},
                             {"Ancient Breath", "Wake the sleeping world", 34, -12},
                             {"Wire Grass", "When the day is done", 26, 9},
                             {"Dry Summer", "Dancing in the heat", 14, 7},
                             {"Emerald Sun", "All the leaves are green", 39, 4},
                             {"Honeycomb", "The flowers bloom", 38, -2},
                             {"Open Hands", "We are alive", 0, -3}};
static_assert(std::size(studies) == helio::fauna::count);
struct Recipe
{
    int mode;
    float body, diction, attack, tail, pace, air, feel;
};
constexpr Recipe recipes[] = {
    {Call, .15f, 0, .011f, .16f, 1, .33f, .37f},         {Song, .38f, .16f, .08f, .29f, 1, .31f, .45f},
    {Lyrics, .28f, .89f, .018f, .19f, .83f, .25f, .29f}, {Song, .18f, .21f, .14f, .57f, 1, .25f, .59f},
    {Song, .61f, .39f, .28f, .85f, .63f, .47f, .64f},    {Call, .54f, 0, .024f, .34f, 1.53f, .31f, .91f},
    {Speech, .17f, .95f, .014f, .15f, .87f, .85f, .51f}, {Steps, .24f, .83f, .029f, .28f, 1.01f, .19f, .42f}};
constexpr float trim[] = {
#include "Levels.inc"
};
} // namespace
const std::vector<Preset>& library()
{
    static const auto sounds = []
    {
        std::vector<Preset> all;
        all.reserve(total);
        for (int group = 0; group < int(std::size(recipes)); ++group)
            for (int i = 0; i < helio::fauna::count; ++i)
            {
                auto& s = studies[i];
                auto r = recipes[group];
                const auto& a = helio::fauna::animal(i);
                std::string name = a.name;
                auto p = defaults();
                const float x = float(i * 17 % 41) / 40, y = float((i * 23 + 7) % 41) / 40;
                p[Species] = float(i);
                p[Partner] = float(s.partner);
                p[Mode] = float(r.mode);
                p[Body] = r.body;
                p[SpeechMix] = r.diction;
                p[Attack] = r.attack;
                p[Tail] = r.tail;
                p[Pace] = r.pace;
                p[Air] = r.air;
                p[Feeling] = r.feel;
                p[Stretch] = .28f + .44f * x;
                p[Closure] = .3f + .35f * y;
                p[Gape] = .37f + .31f * x;
                p[Material] = .61f + .32f * y;
                p[Drift] = 4 + 10 * x;
                p[Vibrato] = 8 + 17 * y;
                p[Speed] = 4 + 2.1f * x;
                p[Colour] = .34f + .29f * y;
                p[Field] = .19f + .19f * x;
                p[Vowel] = float((5 * i + 1 + group) % tract::vowels);
                std::string words = s.line;
                switch (group)
                {
                case 0:
                    name += " - " + std::string(a.action);
                    p[Body] = (i >= 36 ? 0 : .08f);
                    p[Colour] = .5f;
                    p[Gape] = .5f;
                    p[Twin] = 0;
                    p[Feeling] = .24f;
                    p[Roughness] = .45f;
                    break;
                case 1:
                    name += " - " + std::string(s.scene);
                    p[Register] = float(s.tone);
                    if (i == 40)
                    {
                        p[SpeechMix] = .93f;
                        p[Vowel] = 1;
                    }
                    p[Focus] = .88f;
                    p[Field] = .43f + .33f * y;
                    break;
                case 2:
                    name += " - " + words;
                    p[Register] = float(std::clamp(s.tone / 2, -5, 4));
                    p[Vibrato] = 12;
                    p[Field] = .31f;
                    p[Focus] = .88f;
                    break;
                case 3:
                    name += " + " + std::string(helio::fauna::animal(s.partner).name);
                    p[Duet] = .59f + .31f * x;
                    p[Width] = .91f;
                    p[Interval] = float(std::array{7, -5, 12, 4, 3, 0, -12}[i % 7]);
                    p[Blend] = .18f + .42f * y;
                    p[Vibrato] = 13 + 13 * x;
                    p[Register] = float(s.tone / 2);
                    break;
                case 4:
                    name += " - Midnight";
                    p[Register] = float(-12 - i % 8);
                    p[Length] = 1.2f + .42f * y;
                    p[Tongue] = .27f;
                    p[Throat] = .75f;
                    p[Twin] = .28f + .57f * y;
                    p[Interval] = -12;
                    p[Roughness] = .54f + .31f * x;
                    p[Closure] = .71f;
                    p[Speed] = 2.9f + x;
                    p[Nose] = .24f + .66f * y;
                    p[Field] = .1f;
                    p[Resonance] = .76f;
                    break;
                case 5:
                    name += " - " + std::string(studies[s.partner].scene);
                    p[Blend] = .49f + .45f * x;
                    p[Duet] = .28f + .34f * y;
                    p[Twin] = .65f;
                    p[Interval] = float(std::array{5, -7, 11, 12, -12, 2}[i % 6]);
                    p[Length] = .66f + .8f * x;
                    p[Depth] = .43f + 1.03f * y;
                    p[Register] = float(i % 3 == 0 ? -12 : 0);
                    p[Effort] = 1.28f;
                    p[Roughness] = .83f;
                    p[Pace] = .57f + 1.57f * y;
                    p[Colour] = x;
                    p[Width] = .87f;
                    break;
                case 6:
                    name += " - Secrets";
                    words = studies[s.partner].line;
                    p[Effort] = .67f;
                    p[Closure] = .16f;
                    p[Register] = -6;
                    p[Length] = 1.11f;
                    p[Field] = .07f;
                    p[Grit] = .77f;
                    p[Depth] = 1.26f;
                    p[Speed] = 3.75f;
                    break;
                case 7:
                    name += " - " + std::string(s.scene) + " Choir";
                    p[Vibrato] = 24;
                    p[Field] = .34f;
                    p[Duet] = .43f;
                    p[Interval] = float(std::array{0, 7, 12, -5, 3}[i % 5]);
                    p[Register] = float(s.tone / 3);
                    p[Width] = .74f;
                    p[Blend] = .26f;
                    break;
                }
                if (i == helio::fauna::human)
                    p[Field] = 0;
                if (all.size() < std::size(trim))
                    p[Volume] = trim[all.size()];
                Preset preset{name, words, p, {}, group};
                std::string why;
                if (!tract::compile(words, preset.score, why))
                    throw std::runtime_error(name + " " + why);
                all.push_back(std::move(preset));
            }
        return all;
    }();
    return sounds;
}
} // namespace fauna
