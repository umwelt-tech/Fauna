#include "Fauna.h"
#include <bit>

namespace helio::fauna
{
namespace
{
struct Knot
{
    float time;
    Gesture value, tangent;
};
#include "../sound/Calls.inc"
static_assert(std::size(animals) == count);

inline float unit(float x) noexcept
{
    return std::clamp(x, 0.f, 1.f);
}
inline float lerp(float a, float b, float x) noexcept
{
    return a + x * (b - a);
}
using Fields = std::array<float, 7>;
} // namespace

const Call& animal(int id) noexcept
{
    return animals[std::clamp(id, 0, count - 1)];
}
Gesture gesture(int id, float position) noexcept
{
    const Call& c = animal(id);
    position = unit(position);
    const auto* start = knots + c.first;
    const auto* end = start + c.size - 1;
    const auto* b =
        std::upper_bound(start + 1, end, position, [](float x, const Knot& k) { return x < k.time; });
    const auto* a = b - 1;
    float d = b->time - a->time, t = (position - a->time) / d;
    float u = t * t * (3 - 2 * t), m = (1 - t) * (1 - t) * t * d, n = (t - 1) * t * t * d;
    auto av = std::bit_cast<Fields>(a->value), bv = std::bit_cast<Fields>(b->value);
    auto as = std::bit_cast<Fields>(a->tangent), bs = std::bit_cast<Fields>(b->tangent);
    for (std::size_t i = 0; i < av.size(); ++i)
        av[i] = lerp(av[i], bv[i], u) + m * as[i] + n * bs[i];
    return std::bit_cast<Gesture>(av);
}

void Voice::update(const Controls& s, float frequency, float inv, float velocity, uint32_t seed,
                   bool released) noexcept
{
    if (!running)
        random = (seed ^ 0x94a2873bu) | 1u;
    auto effort = singer.move(s, frequency, inv * 16, velocity, seed, released, !running);
    organ.configure(s.anatomy, effort, inv, !running);
    running = true;
}

Stereo Voice::next() noexcept
{
    random ^= random << 13;
    random ^= random >> 17;
    random ^= random << 5;
    float noise = float(int32_t(random)) * (1.f / 2147483648.f);
    float drive = organ.process(noise);
    return {drive, drive};
}

Status Voice::status() const noexcept
{
    return {organ.pitch(),   organ.areaMM2(), organ.measured(),
            organ.contact(), organ.flowML(),  organ.lungKPa()};
}
} // namespace helio::fauna
