#include "Exciter.h"
#include <numbers>

namespace fauna
{
namespace
{
constexpr float pi = std::numbers::pi_v<float>;
float unit(float x) noexcept
{
    return std::clamp(x, 0.f, 1.f);
}
float sq(float x) noexcept
{
    return x * x;
}
} // namespace

void Exciter::Spring::tune(float frequency, float dt) noexcept
{
    q = std::tan(pi * std::min(.34f, frequency * dt));
}
void Exciter::Spring::move(float force, float damping) noexcept
{
    float mid = (v + q * (force - x)) / (1 + q * (q + damping));
    x += 2 * q * mid;
    v = 2 * mid - v;
}
void Exciter::Spring::excite(float bias, float gain, float disturbance) noexcept
{
    // The drive does work on the returning tissue. Edge losses increase
    // with strain and speed, limiting the excursion without clipping.
    const float strain = x - bias;
    const float loss = .135f - gain + .83f * (sq(strain) + sq(v));
    move(bias + disturbance, loss);
}

void Exciter::update(Organ type, const helio::fauna::Controls& c, float frequency, float inv, float velocity,
                     std::uint32_t seed, bool release, float dimension, float stiffness,
                     float repetition) noexcept
{
    const bool first = type != organ;
    if (first)
    {
        const float before = last;
        reset();
        organ = type;
        random = (seed ^ 0x981d734bu) | 1u;
        tail = before;
        fade = before == 0 ? 0.f : 1.f;
        fadeStep = inv / .003f;
    }
    if (type == Organ::Off)
        return;
    size = unit(dimension);
    tension = unit(stiffness);
    pulse = unit(repetition);
    if (valve())
    {
        auto settings = c;
        auto& a = settings.anatomy;
        // Both bronchial labia see a common pressure reservoir. The
        // independently tuned second margin can cross into another register.
        a.bird = type == Organ::Syrinx;
        if (a.bird)
            a.twin = .18f + .82f * a.twin;
        const float scale = std::exp2(1.55f * (size - .5f));
        a.fold *= scale;
        a.gap *= std::sqrt(scale);
        a.stress *= .5f + tension;
        // Retain a small pull towards the unloaded pitch of a long or
        // short fold. Most of the allowed excursion belongs to its call.
        a.lock = .5f + .5f * a.lock;
        a.muscles.stretch = unit(a.muscles.stretch + .61f * (tension - .5f));
        a.muscles.adduction = unit(a.muscles.adduction + .29f * (tension - .5f));
        a.cycle = 2 / (.36f + (a.bird ? 12 : 7) * sq(pulse));
        tissue.update(settings, frequency, inv, velocity, seed, release);
        return;
    }
    const auto drive = singer.move(c, frequency, 16 * inv, velocity, seed, release, first);
    hz = std::clamp(drive.hz, 8.f, .36f / inv);
    target = std::clamp(drive.drive * drive.voicing, 0.f, 2.5f);
    grit = unit(drive.texture);
    breath = unit(drive.aspiration);
    flex = unit(drive.compliance);
    seal = unit(c.anatomy.muscles.adduction + .52f * drive.contact);
    steps = inv >= 1.f / 36000 ? 4 : inv >= 1.f / 65000 ? 2 : 1;
    dt = inv / steps;
    smooth = 1 - std::exp(-dt * 68);
    speed = 1 - std::exp(-dt * 510);
    leak = 1 - std::exp(-dt * 2 * pi * 19);
    // A closed valve is stiffer than a free one. Reduce the sustaining
    // tension in proportion to the fraction of the last cycles in contact.
    // For wings, centre the two slightly unequal roots on the played key.
    float rateRatio = 1;
    if (type == Organ::Baleen)
        rateRatio = 1 / std::sqrt(1 + .021f * contact);
    if (type == Organ::Nasal)
        rateRatio = 1 / std::sqrt(1 + .012f * contact * pressure / (.29f + pressure));
    if (type == Organ::Wing)
        rateRatio = 1 / std::sqrt(1.001f + .007f * size);
    primary.tune(hz * rateRatio, dt);
    const float rate = (.8f + .2f * c.rate) * (1 + .11f * drive.contact);
    switch (type)
    {
    case Organ::Baleen:
        // The opposing fatty pad is heavy and mobile. A compliant
        // return sac takes up air and opposes the incoming pressure.
        secondary.tune(hz * (.56f + .35f * tension), dt);
        cavity.tune(48 + 162 * (1 - size), dt);
        cadence = rate * (.18f + 1.65f * sq(pulse));
        break;
    case Organ::Nasal:
        // High-tension paired lips plus the compressible nasal space.
        secondary.tune(hz * (2.2f + 2.4f * tension), dt);
        cavity.tune(hz * (3.1f + 5.3f * (1 - size)), dt);
        cadence = rate * (.7f + 13 * sq(pulse));
        break;
    case Organ::File:
        // The wing mirror and harp ring after each passing tooth.
        secondary.tune(hz * (1.97f + 1.24f * tension), dt);
        cadence = rate * (1.9f + 19 * sq(pulse));
        break;
    case Organ::Tymbal:
        secondary.tune(hz * (1.58f + 1.8f * tension), dt);
        cavity.tune(hz, dt);
        ribs = tymbalRibs(size);
        cadence = rate * (4 + 71 * sq(pulse));
        break;
    case Organ::Wing:
        // Slightly unequal wing inertias and a flexible trailing edge.
        secondary.tune(hz / rateRatio, dt);
        cavity.tune(hz * (1.72f + 1.38f * tension), dt);
        cadence = rate * (.28f + 6.3f * sq(pulse));
        break;
    default:
        break;
    }
    // Low-rate muscle load only. All radiated frequencies are produced by
    // the contact, flow and spring dynamics below.
    phase += 16 * inv * cadence;
    phase -= std::floor(phase);
    slip = std::sin(2 * pi * phase);
}

float Exciter::baleen(float noise) noexcept
{
    // Pressure across a U-shaped fold falls as the return sac fills.
    // The pad opposing the fold moves under back pressure and contact.
    const float drop = std::max(0.f, pressure * (1 + .15f * slip) - .43f * returnFlow);
    const float load = drop / (drop + .29f);
    const float gap = .57f - .59f * seal + primary.x - .34f * secondary.x;
    const float crush = std::max(0.f, -gap);
    const float collision = crush * (.021f - .05f * std::min(0.f, primary.v));
    primary.excite(.19f * load, load * (.83f + .32f * tension), collision + .04f * grit * load * noise);
    secondary.move(-.51f * crush + .37f * load + .24f * primary.x, .42f + .41f * flex);
    const float opening = std::max(0.f, gap);
    const float flux = opening * std::sqrt(drop) / (1 + .48f * opening);
    returnFlow += smooth * (flux - returnFlow);
    flow += smooth * (flux * 420 * (1 + size) - flow);
    aperture += smooth * (opening - aperture);
    contact += smooth * ((gap < 0 ? 1.f : 0.f) - contact);
    motion += smooth * (unit(1.48f * std::abs(primary.v)) - motion);
    const float jet = flux * (1 + breath * .132f * noise * unit(4 * flux));
    cavity.move(jet, .74f);
    return .55f * (jet + (.27f + .26f * size) * cavity.x - .33f * secondary.v * load);
}

float Exciter::nasal(float noise) noexcept
{
    // A closed pair of phonic lips stores pressure in the nasal space.
    // Increasing preload gives short releases into the second chamber.
    // At low preload the lips can remain parted throughout the stroke.
    const float load = pressure / (pressure + .29f);
    const float rest = .83f - 1.44f * sq(pulse) - .28f * seal;
    const float gap = rest + primary.x - .18f * secondary.x;
    const float overlap = std::max(0.f, -gap);
    const float collision = overlap * load * (.012f - .033f * std::min(0.f, primary.v));
    const float opening = std::max(0.f, gap);
    const float strokePressure = pressure * (1 + .27f * slip * pulse);
    returnFlow += speed * (strokePressure - returnFlow - 1.25f * opening * returnFlow);
    primary.excite(.17f * load + .056f * returnFlow, load * (.83f + .32f * tension),
                   collision + .026f * grit * load * noise);
    secondary.move(overlap * load, .25f + .16f * flex);
    const float jet = opening * std::sqrt(returnFlow) / (1 + .57f * opening);
    flow += smooth * (jet * 43 * (1 + size) - flow);
    aperture += smooth * (opening - aperture);
    contact += smooth * ((gap < 0 ? 1.f : 0.f) - contact);
    motion += smooth * (unit(1.48f * std::abs(primary.v)) - motion);
    cavity.move(jet, .19f + .24f * flex);
    const float turbulence = jet * breath * .084f * noise * unit(4 * jet);
    return (.54f + .57f * sq(pulse)) *
           (jet + (.38f + .71f * pulse) * cavity.v + .19f * secondary.v * load + turbulence);
}

float Exciter::stridulate(float noise) noexcept
{
    // A scraper advances across a row of teeth in the closing stroke.
    // Lifting the scraper on the return stroke frees the wing to decay.
    const float duty = .39f + .45f * tension;
    stroke += dt * cadence;
    if (stroke >= 1)
        stroke -= 1;
    const float force = pressure * unit(12 * stroke) * unit((duty - stroke) * 13);
    tooth += hz * dt * (1 + .023f * grit * noise + .005f * primary.v);
    if (tooth >= 1)
    {
        tooth -= 1;
        if (stroke < duty)
        {
            const float shock =
                force * (.38f + .13f * tension) * (1 - .42f * size) * (1 + .17f * grit * noise);
            primary.v += shock;
            secondary.v += shock * (.72f + .63f * seal);
        }
    }
    primary.move(0, .045f + .078f * (1 - size));
    secondary.move(0, .106f + .15f * flex);
    contact += smooth * (unit(force) - contact);
    motion += smooth * (unit(.69f * std::abs(primary.v)) - motion);
    return .21f * primary.v + .14f * secondary.v;
}

float Exciter::buckle(float noise) noexcept
{
    // The ribs invert one by one as the contracting tymbal muscle pulls.
    // The unloading thresholds are lower, so release produces a separate
    // train of smaller snaps. The abdominal modes store the kinetic energy.
    const float load = pressure / (pressure + .34f);
    const float bias = .22f * load;
    const float drive = load * (.76f + .26f * tension) * (.81f + .32f * slip);
    primary.excite(bias, drive, .034f * grit * noise * load);
    const float strain = (primary.x - bias + .9f) * .55f * ribs;
    // The nearest stable rib count can move by more than one at high
    // pitch. Each rib has a separate pair of latching thresholds.
    const int before = engaged;
    engaged =
        std::clamp(engaged, std::clamp(int(strain + .31f), 0, ribs), std::clamp(int(strain + .72f), 0, ribs));
    const int change = engaged - before;
    if (change)
    {
        float snap = change * (pressure / ribs) * (change > 0 ? 1.f : .53f) * (1 + .19f * grit * noise);
        cavity.v += snap;
        secondary.v += snap * (.55f + .56f * seal);
    }
    cavity.move(0, .065f + .055f * (1 - tension));
    secondary.move(0, .081f + .12f * flex);
    contact += smooth * (unit(pressure) * float(engaged) / ribs - contact);
    motion += smooth * (unit(.61f * std::abs(cavity.v)) - motion);
    return .091f * cavity.v + .37f * secondary.v;
}

float Exciter::flap(float noise) noexcept
{
    // Delayed flight-muscle recruitment supplies positive work on both
    // halves of a stroke. Thoracic elasticity couples the two roots and
    // aerodynamic drag changes sign on reversal.
    const float load = pressure / (pressure + .36f);
    const float power = load * (.76f + .36f * tension);
    const float pull = .19f * load * (1 + .26f * slip);
    const float torque = .032f * (secondary.x - primary.x) + .024f * (secondary.v - primary.v);
    primary.excite(pull, power, torque + .016f * grit * noise * load);
    secondary.excite(.81f * pull, power * (.93f + .07f * slip), -torque - .021f * grit * noise * load);
    const float flap = .55f * primary.v + .45f * secondary.v;
    const float incidence = .75f + primary.x * (.39f + .72f * size);
    const float drag = flap * std::abs(flap) * incidence;
    cavity.move(drag, .16f + .44f * flex);
    motion += smooth * (unit(1.7f * std::abs(flap)) - motion);
    contact += smooth * (unit(2 * std::abs(drag)) - contact);
    return .39f * drag * (1 + .25f * breath * noise) + .24f * cavity.v;
}

float Exciter::next() noexcept
{
    if (organ == Organ::Off)
        return 0;
    float out = 0;
    if (valve())
    {
        out = tissue.next().l;
        motion = unit(tissue.meanExcursion());
        contact = unit(tissue.status().contactRatio);
    }
    else
    {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        const float noise = std::int32_t(random) / 2147483648.f;
        for (int j = 0; j < steps; ++j)
        {
            pressure += speed * (target - pressure);
            float wave = 0;
            switch (organ)
            {
            case Organ::Baleen:
                wave = baleen(noise);
                break;
            case Organ::Nasal:
                wave = nasal(noise);
                break;
            case Organ::File:
                wave = stridulate(noise);
                break;
            case Organ::Tymbal:
                wave = buckle(noise);
                break;
            case Organ::Wing:
                wave = flap(noise);
                break;
            default:
                break;
            }
            mean += leak * (wave - mean);
            out += (wave - mean) / steps;
        }
    }
    fade = std::max(0.f, fade - fadeStep);
    return last = std::lerp(out, tail, fade);
}
float Exciter::meanExcursion() const noexcept
{
    return valve() ? tissue.meanExcursion() : aperture;
}
helio::fauna::Status Exciter::status() const noexcept
{
    if (valve())
        return tissue.status();
    const float area = (organ == Organ::Nasal ? 1.35f : 21.f) * (1 + size) * aperture;
    return {hz, area, 0, contact, flow, pressure};
}
} // namespace fauna
