#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <span>
namespace helio::tract
{
enum Sound
{
    AX,
    AA,
    AE,
    EH,
    IY,
    IH,
    AO,
    OW,
    UH,
    UW,
    AH,
    ER,
    EY,
    OE,
    YY,
    M,
    N,
    NG,
    L,
    Rr,
    W,
    Yy,
    H,
    F,
    V,
    TH,
    DH,
    S,
    Z,
    SH,
    ZH,
    KH,
    P,
    B,
    T,
    D,
    K,
    G,
    CH,
    JH,
    FLAP,
    TRILL,
    GLOTTAL,
    INHALE,
    REST,
    AY,
    AW,
    OY,
    EI,
    OU,
    sounds
};
// Preserve the index of every primitive sound. The additional vowels
// travel from one physical shape to another within a single score slot.
constexpr bool vocalic(int phone)
{
    return (phone >= AX && phone < M) || (phone >= AY && phone < sounds);
}
constexpr int vowels = M, cells = 32, nose = 22, port = 14;
struct Phone
{
    const char *code, *hint;
    int ms;
};
inline constexpr Phone phones[] = {{"ax", "schwa, about", 135},
                                   {"aa", "father", 260},
                                   {"ae", "cat", 230},
                                   {"eh", "bed", 210},
                                   {"iy", "see", 260},
                                   {"ih", "sit", 160},
                                   {"ao", "thought", 240},
                                   {"ow", "go", 235},
                                   {"uh", "book", 160},
                                   {"uw", "moon", 280},
                                   {"ah", "cut", 200},
                                   {"er", "bird", 235},
                                   {"ey", "day", 240},
                                   {"oe", "French deux", 210},
                                   {"yy", "French tu", 230},
                                   {"m", "lips closed, nose", 110},
                                   {"n", "tongue tip, nose", 100},
                                   {"ng", "sing", 130},
                                   {"l", "leaf", 105},
                                   {"r", "red", 105},
                                   {"w", "win", 100},
                                   {"y", "yes", 95},
                                   {"h", "hat", 85},
                                   {"f", "fan", 105},
                                   {"v", "van", 105},
                                   {"th", "thin", 105},
                                   {"dh", "this", 90},
                                   {"s", "sea", 145},
                                   {"z", "zoo", 115},
                                   {"sh", "she", 140},
                                   {"zh", "vision", 105},
                                   {"kh", "loch", 115},
                                   {"p", "pin", 98},
                                   {"b", "bin", 78},
                                   {"t", "tin", 94},
                                   {"d", "din", 75},
                                   {"k", "kin", 115},
                                   {"g", "give", 87},
                                   {"ch", "chin", 140},
                                   {"jh", "gin", 115},
                                   {"tap", "short tongue tap", 48},
                                   {"tr", "rolled R", 180},
                                   {"q", "glottal stop", 65},
                                   {"air", "breath", 230},
                                   {"_", "rest", 130},
                                   {"ay", "sky", 210},
                                   {"aw", "house", 215},
                                   {"oy", "boy", 220},
                                   {"ei", "day with glide", 190},
                                   {"ou", "home with glide", 200}};
static_assert(std::size(phones) == sounds);

namespace speech
{
struct Segment
{
    int phone, ms;
    float stress, pitch;
    int accent;
    bool edge;
    bool weak = false;
    bool focus = false;
    char punctuation = 0;
};

bool parse(std::string_view, std::vector<Segment>&, bool&, std::string&, bool);
Segment timing(std::span<const Segment>, int, bool);
} // namespace speech
// Signed recruitment of opposing muscle groups, quantised in the score.
// A negative Jaw command raises the mandible. Positive Glottis abducts
// the folds, negative Glottis tightens them. Breath drives lung pressure.
enum Muscle
{
    Jaw,
    Root,
    Dorsum,
    Tip,
    Protrude,
    Round,
    Lips,
    Teeth,
    Velum,
    Glottis,
    Breath,
    Groove,
    Lateral,
    Laxity,
    Pharynx,
    muscles
};
struct Motor
{
    using Force = std::array<std::int8_t, muscles>;
    Force from{}, to{};
    std::uint8_t start = 0, finish = 100; // recruitment transition, percent of event duration
    float drive(Muscle muscle, float progress) const noexcept;
};
struct Line
{
    static constexpr int max = 128;
    std::array<speech::Segment, max> event{};
    std::array<Motor, max> motor{};
    int size = 0, syllables = 0;
    unsigned revision = 0;
};
bool compile(std::string_view words, Line& line, std::string& why);
struct Anatomy
{
    float tongue = .5f, throat = .5f, jaw = .5f, nasal = 0, length = 1;
    float valveArea = .077f; // effective glottal area in cm² on the shared mouth scale
    float pressure = 1, grit = .5f, diction = 1, beak = 0;
    float teeth = .55f, sac = 0, membrane = 0;
};
struct Pose
{
    std::array<float, cells> area{};            // cm²
    float length = 17.5f, nasal = 0, voice = 1; // cm, fraction, fraction
    float pressure = 0, flow = 0;               // available glottal pressure (kPa), total flow (L/s)
    float place = .8f, strength = 0, jaw = .5f, tongue = .5f, lips = .5f;
    float dentalGap = 0, sacInflation = 0, membraneMotion = 0; // normalised
};
class Mouth
{
    struct Fibre
    {
        float recruited = 0, x = 0, v = 0;
        void move(float signal, float force, float omega, float damping, float dt) noexcept;
    };
    // Two independent shunt loads on the waveguide. A plug of air on a
    // compliant sac and a membrane on a rim both exchange energy with it.
    struct Branch
    {
        float x = 0, v = 0, q = 0, coupling = 0, loss = 0, l = 0, r = 0;
        void tune(float leftArea, float rightArea, float step, float hz, float aperture, float drag) noexcept;
        float scatter(float& upstream, float& downstream, float contact = 0) noexcept;
    };
    Branch sac, membrane;
    static constexpr int sacPort = 8, membranePort = 6;
    std::array<Fibre, muscles> fibre{};
    std::array<float, muscles> load{};
    std::array<float, cells> right{}, left{}, reflect{}, transmit{};
    std::array<float, cells> nextReflect{}, nextTransmit{};
    std::array<float, nose> forward{}, backward{};
    std::array<float, 3> junction{}, nextJunction{};
    Pose pose{};
    float chamber = 0, prev = 0, mouth = 0, output = 0, dc = 0, phase = 0, prior = 0;
    float jet = 0, dentalJet = 0, breath = 0, filter = 0, eddy = 0, wind = 0, voiced = 0;
    float toothWake = 0;
    float expansion = 0, flutter = 0, stepTime = 17.5f / (35000.f * cells);
    int obstacle = 0;
    unsigned random = 1, toothRandom = 71;
    bool fresh = true;
    void deform(const Anatomy&) noexcept;
    void airflow(const Anatomy&, float dt) noexcept;
    float propagate(float excitation) noexcept;

  public:
    // advance runs on the control clock, process on the host sample clock.
    const Pose& advance(const Motor&, float progress, const Anatomy&, float dt) noexcept;
    float process(float feed, float inv) noexcept;
};
} // namespace helio::tract
