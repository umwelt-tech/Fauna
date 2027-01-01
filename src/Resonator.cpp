#include "Resonator.h"
namespace fauna
{
void Resonator::set(Chamber kind, unsigned mask, float scale, float damping, float inv, float load) noexcept
{
    const bool fresh = type != kind || inputs != mask;
    if (fresh)
    {
        *this = {};
        type = kind;
        inputs = mask;
    }
    const float dt = 16 * inv;
    float k = fresh ? 1 : dt / (.0075f + dt);
    size += k * (std::clamp(scale, 0.f, 1.f) - size);
    loss += k * (std::clamp(damping, 0.f, 1.f) - loss);
    massLoad += (load - massLoad) * dt / (dt + .049f);
    smoothing = std::min(1.f, inv * 51);
    if (kind == Chamber::Bypass)
        return;
    float length = std::exp2(2.8f * (size - .5f));
    float fundamental = 0, r1 = 2, r2 = 3;
    float drag = .088f + .52f * loss * loss;
    float upper = 16000.f / (.66f + 1.7f * loss * loss);
    direct = .71f;
    switch (kind)
    {
    case Chamber::Tube:
        // Open end, closed driver. First three odd pressure modes.
        fundamental = 350 / (4 * .177f * length);
        r1 = 3;
        r2 = 5;
        break;
    case Chamber::Sac:
    {
        // Neck inertance and compliant volume. Distension lowers the
        // Helmholtz frequency, the surrounding tissue damps the upper modes.
        const float volume = .000083f * length * length * (1 + .38f * massLoad);
        fundamental = 350 / (2 * std::numbers::pi_v<float>)*std::sqrt(.000044f / (.015f * volume));
        r1 = 1.67f;
        r2 = 3.41f;
        upper = 8200 / (1 + 3 * loss);
        drag += .14f;
        break;
    }
    case Chamber::Shell:
        fundamental = 810 / length;
        r1 = 1.61f;
        r2 = 2.81f;
        drag *= .52f;
        direct = .76f;
        break;
    case Chamber::Plate:
        // Flexural frequencies scale inversely with area.
        fundamental = 1260 / (length * length);
        r1 = 2.76f;
        r2 = 5.4f;
        drag *= .42f;
        direct = .82f;
        break;
    case Chamber::Melon:
        fundamental = 2090 / length;
        r1 = 1.88f;
        r2 = 2.46f;
        upper = 14300 / (.64f + loss * length);
        drag += .31f;
        break;
    case Chamber::Membrane:
        fundamental = 550 * std::sqrt(1 + .52f * massLoad) / length;
        r1 = 1.593f;
        r2 = 2.136f;
        drag *= .72f;
        break;
    case Chamber::Mouth:
        upper = 17000 / (.73f + 1.62f * loss * loss);
        break;
    default:
        break;
    }
    cutoff = 1 - std::exp(-2 * std::numbers::pi_v<float> * upper * inv);
    if (kind == Chamber::Mouth)
        return;
    modes[0].tune(fundamental, drag, inv);
    modes[1].tune(fundamental * r1, drag * 1.21f, inv);
    modes[2].tune(fundamental * r2, drag * 1.48f, inv);
    mix = std::sqrt(drag) * (.62f - .27f * loss);
}
} // namespace fauna
