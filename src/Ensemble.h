#pragma once
#include "Fauna.h"
#include "Motor.h"
#include "Exciter.h"
#include "Structure.h"
#include "Resonator.h"
#include <string>
#include <vector>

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
    SourceA,
    SizeA,
    TensionA,
    PulseA,
    SourceB,
    SizeB,
    TensionB,
    PulseB,
    PitchB,
    MixB,
    Stage1,
    Inputs1,
    Scale1,
    Damping1,
    Stage2,
    Inputs2,
    Scale2,
    Damping2,
    Stage3,
    Inputs3,
    Scale3,
    Damping3,
    Stage4,
    Inputs4,
    Scale4,
    Damping4,
    Outlets,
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
                                 {"membrane", "Membrane", 0, 1, 0},
                                 {"sourcea", "Organ A", 0, 7, 1, "", 1},
                                 {"sizea", "Size A", 0, 1, .5f},
                                 {"tensiona", "Tension A", 0, 1, .5f},
                                 {"pulsea", "Pulse A", 0, 1, .5f},
                                 {"sourceb", "Organ B", 0, 7, 0, "", 1},
                                 {"sizeb", "Size B", 0, 1, .5f},
                                 {"tensionb", "Tension B", 0, 1, .5f},
                                 {"pulseb", "Pulse B", 0, 1, .5f},
                                 {"pitchb", "Detune B", -24, 24, 0, " st", .1f},
                                 {"mixb", "Strength B", 0, 1, .5f},
                                 {"stage1", "Body I", 0, 7, 6, "", 1},
                                 {"inputs1", "In I", 0, 3, 1, "", 1},
                                 {"scale1", "Size I", 0, 1, .5f},
                                 {"damping1", "Damping I", 0, 1, .5f},
                                 {"stage2", "Body II", 0, 7, 0, "", 1},
                                 {"inputs2", "In II", 0, 7, 0, "", 1},
                                 {"scale2", "Size II", 0, 1, .5f},
                                 {"damping2", "Damping II", 0, 1, .5f},
                                 {"stage3", "Body III", 0, 7, 0, "", 1},
                                 {"inputs3", "In III", 0, 15, 0, "", 1},
                                 {"scale3", "Size III", 0, 1, .5f},
                                 {"damping3", "Damping III", 0, 1, .5f},
                                 {"stage4", "Body IV", 0, 7, 0, "", 1},
                                 {"inputs4", "In IV", 0, 31, 0, "", 1},
                                 {"scale4", "Size IV", 0, 1, .5f},
                                 {"damping4", "Damping IV", 0, 1, .5f},
                                 {"outlets", "Output taps", 0, 63, 4, "", 1}};
static_assert(std::size(dials) == N);
using Patch = std::array<float, N>;
inline Patch defaults()
{
    Patch p{};
    for (int i = 0; i < N; i++)
        p[i] = dials[i].initial;
    return p;
}
inline int module(int node)
{
    return node < 2 ? SourceA + node * 4 : Stage1 + (node - 2) * 4;
}
inline int routing(int node)
{
    return node == 6 ? int(Outlets) : module(node) + 1;
}
inline bool sourceType(int id)
{
    return id == SourceA || id == SourceB;
}
inline bool bodyType(int id)
{
    return id >= Stage1 && id < Outlets && (id - Stage1) % 4 == 0;
}
inline bool connection(int id)
{
    return id == Outlets || (id > Stage1 && bodyType(id - 1));
}
inline const char* partName(const Patch& p, int node)
{
    const int value = int(p[module(node)]);
    return node < 2 ? organNames[value] : chamberNames[value];
}
inline void naturalStructure(Patch& p, int species)
{
    for (int id = SourceA; id < N; ++id)
        p[id] = dials[id].initial;
    using O = Organ;
    using B = Chamber;
    auto chain = [&](O source, B first, B second)
    {
        p[SourceA] = float(source);
        p[Stage1] = float(first);
        if (second != B::Bypass)
        {
            p[Stage2] = float(second);
            p[Inputs2] = 4;
            p[Outlets] = 8;
        }
    };
    bool bird = species >= 16 && species <= 31;
    p[Beak] = bird ? 1 : 0;
    p[Teeth] = bird || (species >= 10 && species <= 14) || species >= 36 && species <= 39 ? 0 : .55f;
    if (bird)
        chain(O::Syrinx, B::Tube, B::Mouth);
    else if (species == 10 || species == 11)
        chain(O::Baleen, B::Sac, B::Tube);
    else if (species >= 12 && species <= 14)
        chain(O::Nasal, B::Sac, B::Melon);
    else if (species == 36 || species == 37)
        chain(O::File, B::Plate, B::Shell);
    else if (species == 38)
        chain(O::Tymbal, B::Shell, B::Sac);
    else if (species == 39)
        chain(O::Wing, B::Plate, B::Bypass);
    else if (species >= 32 && species <= 34)
        chain(O::Larynx, B::Sac, B::Mouth);
    else
        chain(O::Larynx, B::Mouth, B::Bypass);
}
inline constexpr const char* banks[] = {"Wildlife", "Chimeras"};
inline constexpr int total = 48;
struct Preset
{
    std::string name, words;
    Patch p;
    tract::Sequence score;
    int collection = 0;
    std::string family, tags, description;
};
const std::vector<Preset>& library();
helio::fauna::Anatomy anatomy(int species);
tract::Anatomy mouthFor(const Patch& p, const helio::fauna::Anatomy& geometry, float pressure);
inline constexpr float holdPhase = .78f;
struct Routing
{
    std::array<unsigned, 4> input{};
    // Relations to the two drivers upstream of each node. Completely
    // disconnected branches cannot leak breath noise into the output.
    std::array<unsigned, 6> drivers{};
    unsigned output = 0, live = 0;
    Routing() = default;
    explicit Routing(const Patch& p)
    {
        unsigned connected = (p[SourceA] > 0 ? 1u : 0u) | (p[SourceB] > 0 && p[MixB] > 0 ? 2u : 0u);
        drivers[0] = connected & 1;
        drivers[1] = connected & 2;
        for (int i = 0; i < 4; ++i)
        {
            input[i] = unsigned(p[Inputs1 + 4 * i]) & connected;
            if (input[i])
            {
                connected |= 4u << i;
                for (int j = 0; j < i + 2; ++j)
                    if (input[i] & (1u << j))
                        drivers[2 + i] |= drivers[j];
            }
        }
        live = output = unsigned(p[Outlets]) & connected;
        for (int i = 3; i >= 0; --i)
            if (live & (4u << i))
                live |= input[i];
            else
                input[i] = 0;
    }
    static bool hasMouth(const Patch& p)
    {
        const Routing route(p);
        for (int i = 0; i < 4; ++i)
            if (route.input[i] && Chamber(int(p[Stage1 + 4 * i])) == Chamber::Mouth)
                return true;
        return false;
    }
    bool operator==(const Routing&) const = default;
};
struct Display
{
    unsigned revision = 0, note = 0;
    float elapsed = 0;
    int key = -1, cursor = -1, active = 0;
    std::array<float, 2> movement{}, impact{};
    std::array<float, 4> vibration{};
    float envelope = 0, pitch = 0, flow = 0, glottis = 0, phase = 0, tissue = 0;
    float jaw = 0, tongue = 0, lips = 0, nasal = 0, pressure = 0;
    float dentalGap = 0, sacInflation = 0, membraneMotion = 0, valveExcursion = 0, contact = 0;
    std::array<float, tract::cells> area{};
};
class Ensemble
{
    struct Note
    {
        std::array<Exciter, 2> source{};
        std::array<Resonator, 4> bodies{};
        std::array<Chamber, 4> kinds{};
        Routing route;
        static constexpr auto resting = tract::restDrive();
        float outputGain = 1, fadeWire = 0, last = 0, prior = 0, mix = 0, mixStep = 0;
        float next(float inv) noexcept;
        helio::fauna::Phrasing phrase;
        tract::Sequence line;
        int key = -1, channel = 0, part = 0, pos = 0, tick = 0;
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
    void input(const Patch&, const tract::Sequence&, int status, int a, int b) noexcept;
    void render(const Patch&, float* left, float* right, int count) noexcept;
    Display status() const noexcept { return view; }
};
} // namespace fauna
