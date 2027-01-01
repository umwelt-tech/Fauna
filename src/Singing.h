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
};
} // namespace helio::fauna
