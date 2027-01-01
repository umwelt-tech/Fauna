#include "Fauna.h"
#include "Articulation.h"
#include <numbers>

namespace helio::fauna
{
Recruitment Singer::move(const Controls& s, float hz, float dt, float velocity, std::uint32_t seed,
                         bool releasing, bool initial) noexcept
{
    const auto& type = animal(s.species);
    const auto& form = phrasingTable[std::clamp(s.species, 0, count - 1)];
    const auto& music = s.song;
    if (initial)
    {
        *this = {};
        state = (seed ^ (std::uint32_t(s.species + 1) * 0x63d83595u)) | 1u;
        vibratoPhase = (state & 65535) / 65536.f;
    }
    // Control-rate innovations preserve a common variance across sample rates.
    auto relax = [&](float& x, float speed)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        float k = std::min(.98f, dt * speed);
        x += std::sqrt(k * (2.f - k)) * (std::int32_t(state) / 2147483648.f) - k * x;
    };
    relax(breath, 3.3f);
    relax(movement, 19.f);
    relax(shake, 126.f);
    wander += (movement - wander) * (dt * 5);
    auto advance = [dt](float& x, float frequency)
    {
        x += dt * frequency;
        x -= std::floor(x);
    };
    elapsed = std::min(4.f, elapsed + dt);
    advance(vibratoPhase, music.speed * (1 + .022f * movement));
    float vibrato = std::sin(2 * std::numbers::pi_v<float> * vibratoPhase) *
                    std::clamp((elapsed - .09f) * 3.2f, 0.f, 1.f);
    // The original descriptive call contours are motor influences only.
    // A borrowed contour can change the drive without changing the tissue type.
    advance(cycle, s.rate / type.seconds);
    const auto a = gesture(s.species, cycle);
    const auto b = gesture(s.borrow, cycle);
    auto mix = [&](float Gesture::* member) { return std::lerp(a.*member, b.*member, s.cross); };
    const float motion = s.variation * s.contour;
    float transition = std::max(0.f, 1 - elapsed / form.transition);
    float inflection = std::clamp(mix(&Gesture::pitch), -12.f, 12.f);
    float irregular = music.flutter * (.25f + type.jitter);
    float cents = music.vibrato * vibrato + music.drift * (1.8f * wander + .3f * movement) +
                  irregular * 9 * shake +
                  motion * ((1 - music.focus) * 14 * inflection - 41 * transition - (releasing ? 18 : 0));

    Recruitment out;
    out.hz = hz * std::exp2(cents / 1200.f);
    out.voicing = s.voicing;
    out.drive = s.breathDrive * s.pressure *
                std::clamp(1 + motion * (.33f * (mix(&Gesture::level) - .5f) + .07f * breath) +
                               irregular * .06f * shake,
                           .35f, 1.5f);
    out.contact = .32f * (velocity - .61f) + .34f * s.colour +
                  motion * (.22f * mix(&Gesture::edge) + form.colour * transition +
                            .11f * (mix(&Gesture::gape) - .5f)) +
                  .035f * irregular * shake;
    // Translate differences between profiles into valve geometry, elastic
    // loading, viscous losses and turbulence. Insects use an effective
    // membrane and air sac, not a species-specific simulation of each wing.
    out.contact += .35f * (type.effort - .45f) + .31f * (.3f - type.direct);
    if (type.primary == Pulse || type.primary == Tick || type.primary == Tymbal)
        out.contact += .2f;
    out.texture = irregular;
    out.aspiration =
        (1.1f + .65f * type.noise + .56f * motion * mix(&Gesture::wind)) * s.anatomy.muscles.abduction;
    out.compliance =
        std::clamp(.25f * (type.shading + type.loading) + .62f * s.anatomy.muscles.blend, 0.f, 1.f);
    out.cavityHz = form.side;
    out.loading = form.passage;
    return out;
}
} // namespace helio::fauna
