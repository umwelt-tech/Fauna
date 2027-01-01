#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace helio::fauna
{
// A three-port vocal tract using travelling power waves. Each arm stores
// outgoing waves over a round trip. The two openings radiate half way along
// their return paths. Area and acoustic length are independent controls.
class VoiceBox
{
    struct Value
    {
        float v = 0, step = 0;
        void move(float next, bool first) noexcept
        {
            if (first)
                v = next;
            step = (next - v) * (1.f / 16.f);
        }
        float now() noexcept
        {
            const auto result = v;
            v += step;
            return result;
        }
    } lengths[3], radius[3], mouth, port, strength;

    static constexpr unsigned length = 1024, mask = length - 1;
    struct Arm
    {
        float data[length]{};
        float loss = 0;
        float read(float d, unsigned head, unsigned used) const noexcept
        {
            unsigned whole = unsigned(d);
            float w = d - float(whole);
            unsigned i = (head - whole) & mask;
            auto a = used >= whole ? data[i] : 0.f;
            auto b = used > whole ? data[(i - 1) & mask] : 0.f;
            return a + w * (b - a);
        }
    } branch[3];
    unsigned head = 0, used = 0;
    float blocked = 0;

  public:
    void set(float inv, float tube, float side, float opening, float sideArea, float lengthFactor,
             float weight, bool first) noexcept
    {
        if (first)
        {
            head = used = 0;
            for (auto& b : branch)
                b.loss = 0;
            blocked = 0;
        }
        // Round-trip times of the two halves of the main tube, plus a
        // lateral cavity with its own first quarter-wave resonance.
        auto samples = [inv](float seconds) { return std::clamp(seconds / inv, 2.001f, float(length - 3)); };
        float main = .25f / std::max(tube, 18.f);
        lengths[0].move(samples(main * (1.04f - .23f * lengthFactor)), first);
        lengths[1].move(samples(main * (.96f + .18f * lengthFactor - .12f * opening)), first);
        lengths[2].move(samples(.5f / std::max(side, 25.f)), first);

        // With a = sqrt(area / sum(area)), S = 2 a a^T - I. The endpoint
        // matrices are orthogonal. Interpolating a along its chord keeps
        // ||a|| <= 1, so the scattering matrix cannot amplify wave energy.
        float area = .11f + 2.7f * opening * opening;
        float scale = 1.f / std::sqrt(1.f + area + sideArea);
        radius[0].move(scale, first);
        radius[1].move(std::sqrt(area) * scale, first);
        radius[2].move(std::sqrt(sideArea) * scale, first);
        mouth.move(.87f - .27f * opening, first);
        port.move(.8f - .18f * std::min(1.f, sideArea), first);
        strength.move(weight, first);
    }
    float propagate(float drive) noexcept
    {
        const float d0 = lengths[0].now(), d1 = lengths[1].now(), d2 = lengths[2].now();
        const float a = radius[0].now(), b = radius[1].now(), c = radius[2].now();
        const float lips = mouth.now(), vent = port.now();
        const float end = branch[1].read(.5f * d1, head, used);
        const float nasal = branch[2].read(.5f * d2, head, used);
        auto incoming = [&](int k, float delay)
        {
            auto& tube = branch[k];
            float v = tube.read(delay, head, used);
            tube.loss += .79f * (v - tube.loss);
            return tube.loss;
        };
        const float x = .41f * drive + .56f * incoming(0, d0);
        const float y = -lips * incoming(1, d1);
        const float z = -vent * incoming(2, d2);
        float pressure = 2.f * (a * x + b * y + c * z);
        branch[0].data[head] = a * pressure - x;
        branch[1].data[head] = b * pressure - y;
        branch[2].data[head] = c * pressure - z;
        head = (head + 1) & mask;
        used = std::min(used + 1, length);
        float rad = end * (1.45f - lips) + nasal * (.96f - .46f * vent);
        // A small differential component represents loss at the openings.
        float y0 = rad + .27f * (rad - blocked);
        blocked = rad;
        return y0 * strength.now();
    }
};
} // namespace helio::fauna
