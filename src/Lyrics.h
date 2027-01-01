#pragma once
#include "Motor.h"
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
constexpr int vowels = M;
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
// The editor retains the pronunciation for labels and inspection. Only
// the Sequence base is published to a playing voice.
struct Line : Sequence
{
    std::array<speech::Segment, max> event{};
    int syllables = 0;
};
bool compile(std::string_view words, Line& line, std::string& why);
bool compile(std::string_view words, Sequence& sequence, std::string& why);
} // namespace helio::tract
