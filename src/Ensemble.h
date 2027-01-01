#pragma once
#include "Fauna.h"
#include "Lyrics.h"

namespace fauna
{
using namespace helio;
enum Parameter
{
    Species,
    Partner,
    Blend,
    Duet,
    Interval,
    Width,
    Effort,
    Stretch,
    Closure,
    Air,
    Length,
    Gape,
    Tongue,
    Throat,
    Nose,
    Material,
    Body,
    Roughness,
    Feeling,
    Drift,
    Vibrato,
    Speed,
    Attack,
    Decay,
    Sustain,
    Tail,
    Pace,
    SpeechMix,
    Colour,
    Depth,
    Focus,
    Grit,
    Resonance,
    Twin,
    Register,
    Volume,
    Teeth,
    Beak,
    Sac,
    Membrane,
    N
};
struct Dial
{
    const char* id;
    const char* label;
    float lo, hi, initial;
    const char* unit = "";
    float step = .001f;
};
inline constexpr Dial dials[] = {{"species", "Voice", 0, 40, 0, "", 1},
                                 {"partner", "Partner", 0, 40, 22, "", 1},
                                 {"blend", "Borrow", 0, 1, 0},
                                 {"duet", "Duet", 0, 1, 0},
                                 {"interval", "Interval", -24, 24, 7, " st", 1},
                                 {"width", "Width", 0, 1, .58f},
                                 {"effort", "Pressure", .2f, 1.65f, 1, "×"},
                                 {"stretch", "Stretch", 0, 1, .42f},
                                 {"closure", "Closure", 0, 1, .45f},
                                 {"air", "Breath", 0, 1, .28f},
                                 {"length", "Tract", .5f, 1.7f, 1, "×"},
                                 {"gape", "Jaw", 0, 1, .54f},
                                 {"tongue", "Tongue", 0, 1, .5f},
                                 {"throat", "Throat", 0, 1, .5f},
                                 {"nose", "Nasal port", 0, 1, .12f},
                                 {"material", "Tissue", 0, 1, .64f},
                                 {"body", "Body", 0, 1, .29f},
                                 {"rough", "Texture", 0, 1, .37f},
                                 {"feeling", "Motion", 0, 1, .48f},
                                 {"drift", "Drift", 0, 32, 6, " ct", .1f},
                                 {"vibrato", "Vibrato", 0, 75, 14, " ct", .1f},
                                 {"speed", "Rate", 2, 11, 5.3f, " Hz", .01f},
                                 {"attack", "Attack", .002f, .8f, .065f, " s"},
                                 {"decay", "Decay", .04f, 5.f, .75f, " s"},
                                 {"sustain", "Sustain", 0, 1, .88f},
                                 {"tail", "Release", .045f, 1.8f, .25f, " s"},
                                 {"pace", "Pace", .35f, 2.4f, 1, "×"},
                                 {"speech", "Diction", 0, 1, .82f},
                                 {"colour", "Colour", 0, 1, .5f},
                                 {"depth", "Contour", 0, 1.5f, 1, "×"},
                                 {"focus", "Pitch lock", 0, 1, .68f},
                                 {"grit", "Friction", 0, 1, .48f},
                                 {"resonance", "Feedback", 0, 1, .56f},
                                 {"twin", "Twin folds", 0, 1, .09f},
                                 {"register", "Transpose", -24, 24, 0, " st", 1},
                                 {"level", "Output", -48, 9, -7, " dB", .1f},
                                 {"teeth", "Teeth", 0, 1, .55f},
                                 {"beak", "Beak", 0, 1, 0},
                                 {"sac", "Air sac", 0, 1, 0},
                                 {"membrane", "Membrane", 0, 1, 0}};
static_assert(std::size(dials) == N);
using Patch = std::array<float, N>;
inline Patch defaults()
{
    Patch p{};
    for (int i = 0; i < N; i++)
        p[i] = dials[i].initial;
    return p;
}
inline constexpr const char* banks[] = {"Instruments", "Explorations"};
inline constexpr int total = 48;
struct Preset
{
    std::string name, words;
    Patch p;
    tract::Line score;
    int collection = 0;
    std::string family, tags, description;
};
const std::vector<Preset>& library();
helio::fauna::Anatomy anatomy(int species);
tract::Anatomy mouthFor(const Patch& p, const helio::fauna::Anatomy& geometry, float pressure);
// Reference duration of a motor command, before tempo scaling or the held vowel.
inline float seconds(const tract::speech::Segment& e)
{
    return e.ms * (tract::vocalic(e.phone) ? .00136f : .001f);
}
inline int lastVowel(const tract::Line& line)
{
    for (int j = line.size - 1; j >= 0; --j)
        if (tract::vocalic(line.event[j].phone))
            return j;
    return -1;
}
inline constexpr float holdPhase = .78f;
struct Display
{
    unsigned revision = 0, note = 0;
    float elapsed = 0;
    int key = -1, cursor = -1, phone = -1, active = 0;
    float envelope = 0, pitch = 0, flow = 0, glottis = 0, phase = 0, tissue = 0;
    float jaw = 0, tongue = 0, lips = 0, nasal = 0, pressure = 0;
    float dentalGap = 0, sacInflation = 0, membraneMotion = 0, valveExcursion = 0, contact = 0;
    std::array<float, tract::cells> area{};
};
class Ensemble
{
    struct Note
    {
        helio::fauna::Voice source;
        helio::fauna::Phrasing phrase;
        tract::Mouth tract;
        tract::Line line;
        int key = -1, channel = 0, part = 0, pos = 0, finalVowel = -1, tick = 0;
        bool held = false, sustained = false, releasing = false;
        unsigned seed = 0, age = 0;
        float velocity = 0, time = 0, releasedTime = 0, elapsed = 0, env = 0, pan = 0;
        float gain = 0, gainStep = 0, balance = 1;
        float inflection = 0;
        float lastL = 0, lastR = 0, fade = 0, tailL = 0, tailR = 0;
        void frame(const Patch&, float inv, float wheel, float bend, float pressure, Display*) noexcept;
    };
    std::array<Note, 16> notes;
    struct Expression
    {
        float wheel = 0, bend = 0, touch = 0, volume = 1;
        bool pedal = false;
    };
    Expression cc[16]{};
    float inv = 1 / 48000.f, master = 0;
    unsigned serial = 0;
    Display view;

  public:
    void prepare(double sampleRate);
    void panic() noexcept;
    void input(const Patch&, const tract::Line&, int status, int a, int b) noexcept;
    void render(const Patch&, float* left, float* right, int count) noexcept;
    Display status() const noexcept { return view; }
};
} // namespace fauna
