#pragma once
#include <cstdint>
namespace helio::fauna
{
struct Controls;
struct Recruitment;
struct Song
{
    float flutter = .39f, drift = 6, vibrato = 15, speed = 5.4f, focus = .75f;
};

// Changes of respiratory support recruit the jaw and tongue with different
// delays. The motor score remains responsible for each phoneme and closure.
struct Phrasing
{
    float support = 0, reach = 0, opening = 0, flow = 0;
    void begin(std::uint32_t seed) noexcept;
    void move(float dt, int species, float pace, float velocity) noexcept;

  private:
    std::uint32_t random = 1;
    float phase = 0, speed = 1, targetSupport = 0, targetReach = 0;
    void turn() noexcept;
};

// Breathing, tension and small correlated motions are updated at the
// control rate. The source itself is integrated at audio rate or higher.
class Singer
{
  public:
    Recruitment move(const Controls&, float hz, float dt, float velocity, std::uint32_t seed, bool releasing,
                     bool initial) noexcept;

  private:
    std::uint32_t state = 1;
    float elapsed = 0, vibratoPhase = 0, movement = 0, wander = 0, shake = 0, breath = 0, cycle = 0;
    float inflection = 0, centre = 0, level = 0;
};
} // namespace helio::fauna
