#pragma once
#include "Fauna.h"
#include "Structure.h"

namespace fauna
{
// A source receives only muscle recruitment and mechanical dimensions.
// All state belongs to the individual organ of a single playing note.
class Exciter
{
  public:
    void reset() noexcept { *this = {}; }
    void update(Organ type, const helio::fauna::Controls& c, float frequency, float inv, float velocity,
                std::uint32_t seed, bool release, float size, float tension, float pulse) noexcept;
    float next() noexcept;
    float meanExcursion() const noexcept;
    helio::fauna::Status status() const noexcept;
    float movement() const noexcept { return motion; }
    float impact() const noexcept { return contact; }

  private:
    // x is displacement in units of resting excursion. v is velocity
    // divided by natural angular frequency. Implicit midpoint integration.
    struct Spring
    {
        float x = 0, v = 0, q = 0;
        void tune(float frequency, float dt) noexcept;
        void move(float force, float damping) noexcept;
        void excite(float bias, float gain, float disturbance) noexcept;
    };
    Spring primary, secondary, cavity;
    helio::fauna::Voice tissue;
    helio::fauna::Singer singer;
    Organ organ = Organ::Off;
    int steps = 1;
    std::uint32_t random = 1;
    float hz = 0, target = 0, pressure = 0, flow = 0, aperture = 0, motion = 0, contact = 0;
    float size = 0, tension = 0, pulse = 0, grit = 0, breath = 0, seal = 0, flex = 0;
    float dt = 0, smooth = 0, leak = 0, speed = 0, cadence = 0, phase = 0;
    float mean = 0, returnFlow = 0, stroke = 0, tooth = 0, slip = 0;
    int engaged = 0, ribs = 0;
    float tail = 0, last = 0, fade = 0, fadeStep = 0;
    bool valve() const noexcept { return organ == Organ::Larynx || organ == Organ::Syrinx; }
    float baleen(float noise) noexcept;
    float nasal(float noise) noexcept;
    float stridulate(float noise) noexcept;
    float buckle(float noise) noexcept;
    float flap(float noise) noexcept;
};
} // namespace fauna
