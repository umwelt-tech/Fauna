#include "AnimalBody.h"
#include <numbers>

namespace helio::fauna
{
namespace
{
constexpr float pi = std::numbers::pi_v<float>;
constexpr float tissueDensity = 1040;         // kg/m^3
constexpr float density = 1.14f, speed = 350; // kg/m^3, m/s
constexpr float impedance = density * speed;  // specific, Pa s/m
constexpr float area(float diameter)
{
    return .25f * pi * diameter * diameter;
}
} // namespace

// Starting points for editing, not whole-animal biometric fits. See docs/Animal-Anatomy.md.
constinit const std::array<Specimen, 6> specimens{
    {{"Canid", 0, {1, false, 16, 45, .15f, 1.2f, .32f, 1, 245, 22, 19, 310, .18f}},
     {"Cat", 5, {1, false, 7.5f, 55, .067f, .91f, .38f, 1, 90, 9, 8, 115, .32f}},
     {"Wapiti", 3, {1, false, 32, 91, .32f, 1.6f, .21f, 1, 671, 38, 29, 650, .1f}},
     {"Elephant", 15, {1, false, 90, 22, .89f, 1.95f, .52f, 1, 700, 94, 142, 2000, 1}},
     {"Sparrow", 25, {1,    true, 1.8f, 144,  .024f, 1.35f, .54f, 1,    36, 1.85f,
                      3.4f, 45,   0,    .75f, 2.3f,  .3f,   .76f, .04f, 7,  .56f}},
     {"Raven", 22, {1, true, 4.8f, 32,   .052f, 1.1f, .27f, 1,    134, 6.8f,
                    7, 155,  0,    9.2f, 13,    .46f, .93f, .34f, 5,   .8f}}}};

float Anatomy::naturalHz() const noexcept
{
    return 500.f / fold * std::sqrt(stress * 1000.f / tissueDensity);
}

#include "Biomechanics.inc"

void AnimalBody::LowPass::design(float q, int factor) noexcept
{
    float t = std::tan(pi * .435f / factor);
    float inv = 1 / (1 + t / q + t * t);
    b = t * t * inv;
    a1 = 2 * (t * t - 1) * inv;
    a2 = (1 - t / q + t * t) * inv;
    z1 = z2 = 0;
}
float AnimalBody::LowPass::filter(float x) noexcept
{
    float y = b * x + z1;
    z1 = 2 * b * x - a1 * y + z2;
    z2 = b * x - a2 * y;
    return y;
}

void AnimalBody::configure(const Anatomy& g, const Recruitment& r, float inv, bool first) noexcept
{
    if (first)
    {
        *this = {};
        factor = inv >= 1.f / 36000 ? 4 : inv >= 1.f / 65000 ? 2 : 1;
        filter[0].design(.517638f, factor);
        filter[1].design(.707107f, factor);
        filter[2].design(1.931852f, factor);
    }
    dt = inv / factor;
    const float frame = 16 * inv;
    auto follow = [&](float& x, float target, float tau)
    { x += (first ? 1 : 1 - std::exp(-frame / tau)) * (target - x); };
    const auto& m = g.muscles;
    follow(recruitment, r.voicing, .0025f);
    follow(adduction, m.adduction, g.bird ? .003f : .011f);
    follow(compliance, r.compliance, .008f);
    follow(twin, .5f * g.twin, .009f);

    // Longitudinal recruitment changes length and a nonlinear passive
    // stress. Effective tension compensates the strain for a played note.
    const float strain = .29f * (m.stretch - .42f) - .11f * (m.body - .4f);
    const float length = g.fold * (1 + strain);
    const float natural = g.naturalHz() * std::exp(3.25f * strain) / (1 + strain);
    const float discrepancy = std::clamp(std::log2(natural / r.hz), -.25f, .25f);
    primary = std::clamp(r.hz * std::exp2(.17f * (1 - g.lock) * discrepancy), 8.f, .38f / inv);
    const float ratio = 2.48f - .92f * compliance + .66f * strain + .4f * g.whistle;
    valve[0].tune(primary, ratio, dt);
    // Syrinx has separately tensioned bronchi. For other profiles the
    // paired margin is constrained close to the primary's tension.
    // A small mismatch in effective length gives nominal unisons a beat.
    float split = .012f + (g.bird ? g.interval : .09f * g.interval / 12);
    valve[1].tune(std::min(primary * std::exp2(split / 12), .38f / inv), ratio, dt);

    float support = r.drive;
    if (g.cycle > 0)
    {
        airPhase += frame / g.cycle;
        airPhase -= std::floor(airPhase);
        support *= 1 + .22f * g.motion * std::sin(4 * pi * airPhase);
    }
    supply = 1000 * g.pressure * std::clamp(support, 0.f, 2.6f);
    response = 1 - std::exp(-dt / .0012f);
    const float excursion = g.fold * (g.bird ? .023f : .018f);
    const float neutral = std::clamp(g.gap / excursion, .3f, .72f);
    const float preload = .84f * (adduction - .46f) + r.contact - .85f * (m.abduction - .12f);
    // High drive closes a larger fraction of each cycle. A relaxed or
    // abducted valve stays leaky. A soft onset is correspondingly rounder.
    follow(gap,
           std::clamp(neutral - preload + .29f * (1 - support) - .21f * g.pads + .74f * (1 - recruitment) +
                          .71f * strain,
                      -.37f, 1.55f),
           .003f);
    wedge = .025f + .19f * m.abduction + .065f * compliance;
    loss = .16f + .18f * g.damping + .49f * (1 - recruitment);
    gain = (1.26f + .16f * compliance) * recruitment;
    drag = .87f + .21f * strain + .09f * g.pads;
    jitter = r.texture * (.022f + .026f * m.variation);
    follow(aspiration, r.aspiration, .004f);

    // The side chamber models a compliant pocket of volume V and a plug
    // of air in its neck. Scale its nominal aperture with moving anatomy.
    const float neck = std::clamp(g.outlet / g.bore, .3f, 2.f);
    // Estimate the loading frequency from the beak air mass and chamber
    // compliance or the quarter-wave path through the upper airway. The
    // profile carries the resting resonance of the side pocket itself.
    const float loadHz = g.bird ? speed / (2 * pi) * std::sqrt(1000 * area(g.outlet) / (g.beak * g.volume))
                                : 250 * speed / std::lerp(g.length, g.nose, g.port);
    const float cavity = std::lerp(r.cavityHz * std::sqrt(neck), loadHz, .16f) *
                         (1 + .25f * (m.hyoid - m.tongue) - .24f * (m.throat - .5f));
    sac.tune(std::max(60.f, cavity), dt);
    follow(coupling, g.mix * std::clamp(.45f + .23f * r.loading, .4f, .83f), .006f);
    sacLoss = .87f - .59f * g.feedback + .21f * g.wall;
    feedback = .39f * g.feedback;
    // Volume velocity times acoustic impedance gives pressure units.
    // Solve the Bernoulli drop for this pressure including the load.
    scaleArea = 2 * length * excursion;
    flowScale = area(g.bore) / impedance;
    slit = .68f * scaleArea * std::sqrt(2.f / density) / flowScale;
    width = 2 * excursion;
    const float nominal = g.pressure * 1000;
    reference = 2 * nominal * slit / (std::sqrt(slit * slit + 4 * nominal) + slit);
    meterRate = 1 - std::exp(-dt * 75);
    dc = 1 - std::exp(-2 * pi * 24 * dt);
}

float AnimalBody::process(float random) noexcept
{
    float output = 0;
    for (int i = 0; i < factor; ++i)
    {
        pressure += response * (supply - pressure);
        float drop = std::max(0.f, pressure - feedback * (coupling * sac.v + .18f * sac.x));
        float opening = valve[0].open(drop, random, *this);
        if (twin > .0001f)
            opening += twin * (valve[1].open(drop, -random, *this) - opening);
        const float h = slit * opening;
        float flux = h > 0 ? 2 * drop * h / (std::sqrt(h * h + 4 * drop) + h) : 0;
        flow += meterRate * (flux * flowScale - flow);
        meanArea += meterRate * (scaleArea * opening - meanArea);
        meanContact += meterRate * ((opening < .001f ? 1.f : 0.f) - meanContact);

        // Turbulent energy depends on jet Reynolds number and pressure
        // dissipation. With no pressure drop or a sealed gap there is none.
        const float jetSpeed = std::sqrt(2 * std::max(0.f, drop - flux) / density);
        const float reynolds = jetSpeed * width * opening / .015f;
        float turbulent = std::clamp((reynolds - 160) / 1600, 0.f, 1.f);
        float source = flux * (1 + random * aspiration * .18f * turbulent);
        sac.move(source, sacLoss);
        const float wave = std::lerp(source, sac.x, coupling);
        mean += dc * (wave - mean);
        output = .32f * (wave - mean) / reference;
        if (factor > 1)
            for (auto& section : filter)
                output = section.filter(output);
    }
    return output;
}
} // namespace helio::fauna
