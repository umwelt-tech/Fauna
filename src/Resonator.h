#pragma once
#include "Motor.h"
#include "Structure.h"
#include <numbers>

namespace fauna
{
// A resonator can receive either sound source or any combination of
// preceding resonators. Each copy owns its physical state, even if two
// stages are the same kind of organ.
class Resonator
{
    struct Mode
    {
        float x = 0, v = 0, q = 0, drag = 0, response = 0;
        void tune(float hz, float loss, float inv) noexcept
        {
            // Implicit midpoint mass and compliance, with pre-warped
            // frequency. Force is supplied by the upstream pressure.
            q = std::tan(std::numbers::pi_v<float> * std::min(.405f, hz * inv));
            drag = loss;
            response = 1 / (1 + q * (q + drag));
        }
        float move(float force) noexcept
        {
            float mid = (v + q * (force - x)) * response;
            x += 2 * q * mid;
            v = 2 * mid - v;
            return mid;
        }
    };
    Mode modes[3];
    helio::tract::Mouth mouth;
    Chamber type = Chamber::Bypass;
    float size = .5f, loss = .5f, massLoad = 0, energy = 0, cutoff = 0, smoothing = 0, mix = 0;
    float radiation = 0, direct = 1;

  public:
    unsigned inputs = 0;
    float gain = 1;
    float vibration() const noexcept { return energy / (energy + .055f); }
    void set(Chamber kind, unsigned mask, float scale, float damping, float inv, float load) noexcept;
    const helio::tract::Pose& shape(const helio::tract::Motor& motion, float phase, helio::tract::Anatomy a,
                                    float dt) noexcept
    {
        a.length *= std::exp2(1.35f * (size - .5f));
        a.grit *= 1.25f - .5f * loss;
        return mouth.advance(motion, phase, a, dt);
    }
    float process(float feed, float inv) noexcept
    {
        float output = feed;
        if (type == Chamber::Mouth)
        {
            float sound = mouth.process(feed, inv);
            radiation += cutoff * (sound - radiation);
            output = radiation;
        }
        else if (type != Chamber::Bypass)
        {
            float v0 = modes[0].move(feed);
            float v1 = modes[1].move(feed);
            float v2 = modes[2].move(feed);
            float pressure = direct * feed + mix * (v0 + .63f * v1 + .35f * v2);
            // Melon transmits through a compliant bulk medium. The air
            // sac stores some of its volume as displacement at its neck.
            if (type == Chamber::Melon || type == Chamber::Sac)
                pressure += .22f * modes[0].x;
            radiation += cutoff * (pressure - radiation);
            output = radiation;
        }
        energy += smoothing * (std::abs(output) - energy);
        return output;
    }
};
} // namespace fauna
