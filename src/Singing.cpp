#include "Fauna.h"
#include "Articulation.h"
#include <numbers>

namespace helio::fauna
{
void Phrasing::begin(std::uint32_t seed) noexcept
{
    *this = {};
    random = (seed * 2654435761u) | 1u;
    turn();
}

void Phrasing::turn() noexcept
{
    auto draw = [this]
    {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return float(random >> 8) / 16777216.f;
    };
    // Alternate a short push and a slower relaxation. Each changes how far
    // the tongue reaches, with some independence from respiratory support.
    const bool push = targetSupport <= 0;
    targetSupport = (push ? 1.f : -1.f) * (.48f + .52f * draw());
    targetReach = 1.6f * draw() - .8f - .28f * targetSupport;
    speed = (push ? 1.22f : .85f) * (.72f + .56f * draw());
}

void Phrasing::move(float dt, int species, float pace, float velocity) noexcept
{
    // Integrate the preceding frame's mouth flow (L/s). An open, forceful
    // call spends its air faster than a soft call or a constricted vowel.
    const float span = std::clamp(.22f + .22f * animal(species).seconds, .28f, 1.1f);
    const float rate = speed * (.64f + .36f * pace) / span;
    phase += dt * rate * (.65f + .24f * velocity + std::min(.65f, 1.65f * flow));
    if (phase >= 1)
    {
        phase -= 1;
        turn();
    }
    const float step = dt * rate;
    support += (targetSupport - support) * (step * 3.6f);
    opening += (support - opening) * (step * 5.2f);
    reach += (targetReach - reach) * (step * 2.7f);
}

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
    advance(vibratoPhase, music.speed * (1 + .046f * wander + .032f * breath));
    float vibrato = std::sin(2 * std::numbers::pi_v<float> * vibratoPhase) *
                    std::clamp((elapsed - .09f) * 3.2f, 0.f, 1.f) *
                    std::clamp(.78f + .31f * wander + .24f * breath, .18f, 1.25f);
    // The original descriptive call contours are motor influences only.
    // A borrowed contour can change the drive without changing the tissue type.
    advance(cycle, s.rate / type.seconds * std::clamp(1 + .15f * breath + .2f * wander, .65f, 1.4f));
    const auto a = gesture(s.species, cycle);
    const auto b = gesture(s.borrow, cycle);
    auto mix = [&](float Gesture::* member) { return std::lerp(a.*member, b.*member, s.cross); };
    const float motion = s.variation * s.contour;
    float transition = std::max(0.f, 1 - elapsed / form.transition);
    // Limit the pitch reach of large calls for polyphonic playing. Muscle
    // inertia also carries the end of one contour into the next.
    float pitch = std::clamp(mix(&Gesture::pitch), -5.f, 5.f);
    inflection += (pitch - inflection) * (dt * 32);
    // Some species spend much of a call below their home pitch. Let the
    // slow bias relax back towards the key while retaining the fast turns.
    centre += (inflection - centre) * (dt * 1.5f);
    const float turn = std::clamp(inflection - centre, -4.f, 4.f);
    level += (mix(&Gesture::level) - .5f - level) * (dt * 51);
    float irregular = music.flutter * (.25f + type.jitter);
    float cents = music.vibrato * vibrato + music.drift * (1.8f * wander + .3f * movement) +
                  irregular * 9 * shake +
                  motion * (1 - music.focus) * (22 * turn - 76 * transition - (releasing ? 44 : 0));

    Recruitment out;
    out.hz = hz * std::exp2(cents / 1200.f);
    out.voicing = s.voicing;
    out.drive =
        s.breathDrive * s.pressure *
        std::clamp(1 + motion * (.51f * level + .085f * breath) + irregular * .06f * shake, .35f, 1.5f);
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
