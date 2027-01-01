#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace helio::fauna
{
// A causal comb whose time coordinate is glottal phase. The duration of a
// cycle can change sample by sample, including during a very long glide.
// Across arbitrarily many wraps the only running sum covers one period.
class PitchFocus
{
  public:
    void reset() noexcept
    {
        write = read = 0;
        age = 0;
        energy = cleanEnergy = 0;
        gain = 1;
        amount = 0;
        active = history = false;
    }

    void set(float requested, float invRate, float step, bool first, float release = 0.f) noexcept
    {
        requested = std::clamp(requested, 0.f, 1.f);
        const float time = 16 * invRate;
        if (!active && requested == 0)
            return;
        if (!active)
        {
            reset();
            active = true;
        }
        if (first)
            amount = requested;
        const float next = amount + (requested - amount) * std::min(1.f, 224 * time);
        if (requested == 0 && next < .0001f)
        {
            reset();
            return;
        }
        ramp = (next - amount) / 16;
        // The lowest registers have few cycles to spare at a note change.
        // At the top of the range a period approaches the width of the
        // interpolator. Reduce regeneration smoothly before that happens.
        const float span = std::clamp(step * capacity - 1.1f, 0.f, 1.f);
        const float treble = std::clamp((.33f - step) * 6.f, 0.f, 1.f);
        const float decay = std::exp(-invRate / (.058f * std::max(step, .000001f)));
        pole = span * treble * std::min(.771f, decay) * (1.f - std::clamp(release, 0.f, 1.f));
        memory = 1 - std::exp(-invRate * 66.f);
        const float ratio = std::clamp((energy + 1.e-10f) / (cleanEnergy + 1.e-10f), .72f, 2.05f);
        const float target = std::sqrt(ratio);
        gainRamp = std::min(.91f, 31.f * time) * (target - gain) / 16;
    }

    bool enabled() const noexcept { return active; }

    // delta is the actual distance to the next sample, in source cycles.
    float process(float input, float delta) noexcept
    {
        float filtered = input;
        auto pop = [&]()
        {
            age -= samples[read & mask].step;
            ++read;
            history = true;
        };
        if (write - read >= capacity - 2)
            pop();
        // Bounded work even on a discontinuous controller jump. If the new
        // period skips a large part of the old one, reacquire fresh history.
        for (unsigned j = 0; j < 8 && write - read >= 3; ++j)
        {
            if (age < 1.0 + samples[read & mask].step)
                break;
            pop();
        }
        float coefficient = amount * pole;
        if (write - read >= 3 && history && age >= 1.)
        {
            const auto& here = samples[read & mask];
            if (age < 1. + here.step)
            {
                const float x = static_cast<float>((age - 1.) / here.step);
                // Catmull-Rom cubic. Sum of absolute weights is at most
                // 1.25, so even the worst one-step feedback norm is < 1.
                const float a = samples[(read - 1) & mask].value, b = here.value;
                const float c = samples[(read + 1) & mask].value, d = samples[(read + 2) & mask].value;
                const float z =
                    b + .5f * x * (c - a + x * ((2 * a - 5 * b + 4 * c - d) + x * (-a + 3 * b - 3 * c + d)));
                filtered += coefficient * (z - input);
            }
            else
            {
                read = write;
                age = 0;
                history = false;
            }
        }
        const float advance = std::clamp(delta, .0000001f, .46f);
        samples[write & mask] = {filtered, advance};
        ++write;
        age += advance;
        energy += memory * (input * input - energy);
        cleanEnergy += memory * (filtered * filtered - cleanEnergy);
        const float out = filtered * (1 + amount * (gain - 1));
        amount += ramp;
        gain += gainRamp;
        return out;
    }

  private:
    static constexpr unsigned capacity = 8192, mask = capacity - 1;
    struct Sample
    {
        float value, step;
    };
    std::array<Sample, capacity> samples{};
    unsigned read = 0, write = 0;
    double age = 0;
    float energy = 0, cleanEnergy = 0, memory = 0, gain = 1, gainRamp = 0;
    float pole = 0, amount = 0, ramp = 0;
    bool active = false, history = false;
};
} // namespace helio::fauna
