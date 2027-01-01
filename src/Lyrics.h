#pragma once
#include <algorithm>
#include <array>
#include <cmath>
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
    return phone < int(M) || (phone >= AY && phone < sounds);
}
constexpr int vowels = M, cells = 32, nose = 22, port = 14, knots = 12;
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
struct Line
{
    static constexpr int max = 128;
    std::array<speech::Segment, max> event{};
    std::array<int, max + 1> onset{};
    int size = 0, syllables = 0;
};
bool compile(std::string_view words, Line& line, std::string& why);
struct Pose
{
    std::array<float, cells> area{};
    float length = 17.5f, nasal = 0, opening = 1, pressure = 1, voice = 1, air = 0;
    float buzz = 0, hiss = 0, burst = 0, place = .8f, strength = 0, colour = 0, semis = 0;
    int phone = AX;
    float tuned = 0;
};

Pose pose(int phone, int neighbour, float progress, float tongue, float throat, float jaw);
class Mouth
{
    std::array<float, cells> right{}, left{}, area{}, k{}, target{};
    std::array<float, nose> forward{}, backward{};
    Pose aim{}, current{};
    float prev = 0, low = 0, noise = 0, mouth = 0, output = 0, dc = 0, phase = 0, prior = 0;
    unsigned random = 1;
    bool fresh = true;
    float propagate(float excitation, float dt) noexcept;

  public:
    void shape(const Pose& pose) noexcept;
    float process(float feed, float inv) noexcept;
};
} // namespace helio::tract
