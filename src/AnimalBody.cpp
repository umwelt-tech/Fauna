#include "AnimalBody.h"
#include <numbers>
#include <complex>

namespace helio::fauna
{
namespace
{
constexpr float pi = std::numbers::pi_v<float>;
constexpr float tissueDensity = 1040;                        // kg/m^3
constexpr float impedance = Airway::density * Airway::speed; // specific, Pa s/m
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
    return pressurePitch(pressure);
}
float Anatomy::pressurePitch(float kPa) const noexcept
{
    float hz = 500.f / fold * std::sqrt(stress * 1000.f / tissueDensity);
    if (bird || pads <= 0)
        return hz;
    // Reduced mass and compliance of a medial pad. The low-pressure
    // endpoint fits the 22 Hz example in Herbst et al. (2023), Fig. 2.
    // These are effective ratios, not measurements of pad mass or modulus.
    float load = pads * pads * pads;
    float inertia = 1 + 8 * load;
    float compliance = 1 + 53 * load;
    float stretch = 1 + load * 2.9f * std::max(0.f, kPa - .8f);
    return hz * stretch / std::sqrt(inertia * compliance);
}

void Radiation::set(float headMM, float apertureMM, float degrees, float fs, bool first) noexcept
{
    if (first)
        u = v = w = 0;
    if (degrees <= .001f)
    {
        shadow = opening = 1;
        return;
    }
    // For one pole, |H|^2 = 1/(1 + 4 (fs*tau)^2 sin^2(pi*f/fs)).
    auto pole = [fs](float tau)
    {
        float x = 2 * fs * tau;
        return 2.f / (1 + std::sqrt(1 + x * x));
    };
    float theta = degrees * (pi / 180);
    float propagation = .001f / Airway::speed;
    shadow = pole(1.08f * propagation * headMM * std::sin(.5f * theta));
    // 2 J1(x)/x = 1 - x^2/8 + ... for x = ka sin(theta).
    // Approximate the main lobe by a pair of equal poles, without sidelobes.
    opening = pole(.5f * apertureMM * propagation * std::sin(theta) / std::sqrt(8.f));
}

float Radiation::project(float p) noexcept
{
    if (shadow == 1 && opening == 1)
    {
        u = v = w = p;
        return p;
    }
    u += opening * (p - u);
    v += opening * (u - v);
    w += shadow * (v - w);
    return w;
}

float Radiation::response(float hz, float fs) const noexcept
{
    float s = std::sin(pi * hz / fs);
    auto power = [s](float c) { return c * c / (c * c + 4 * (1 - c) * s * s); };
    return power(opening) * std::sqrt(power(shadow));
}

float Airway::matchedVolume(const Anatomy& g, float hz, float fs) noexcept
{
    // Cancel the reactive admittance of the open beak AND the closed
    // trachea at the sung frequency. The pressure wave makes a round trip
    // down the trachea, including the fractional tap and its wall loss.
    using Wave = std::complex<float>;
    float omega = 2 * pi * std::min(.42f, hz / fs);
    float n = std::clamp(fs * g.length / (1000 * speed), 1.01f, 2045.f);
    float whole = std::floor(n);
    Wave path = (.998f - .164f * g.wall) * std::polar(1.f, -whole * omega) *
                (1.f + (n - whole) * (std::polar(1.f, -omega) - 1.f));
    Wave load = (1.f - path * path) / (1.f + path * path);
    float s = std::tan(.5f * omega);
    float a = .5f * speed * area(g.bore) / fs;
    float b = .5f * speed * 1000 * area(g.outlet) / (fs * g.beak * area(g.bore));
    float drag = (.11f + .32f * g.wall) * std::sqrt(a * b / g.volume);
    float volume = a * (b * s / (s * s + drag * drag) - load.imag()) / s;
    // A 0.75 mL resting cavity can move between 0.2 and 1.4 mL.
    // Use the same relative excursion for larger or imaginary birds.
    float low = std::max(.1f, g.volume * (.2f / .75f));
    float high = std::min(60.f, g.volume * (1.4f / .75f));
    return std::clamp(volume, low, high);
}

float Anatomy::cavityHz() const noexcept
{
    return Airway::speed / (2 * pi) * std::sqrt(1000.f * area(outlet) / (beak * volume));
}

void Airway::Delay::set(float target, int ticks, bool first) noexcept
{
    if (first)
        value = target;
    step = (target - value) / ticks;
}

void Airway::Tube::set(const Anatomy& g, float samples, int ticks, bool first) noexcept
{
    const auto& m = g.muscles;
    if (first || !blend)
        frames = 0;
    // For very short passages, blend back to the unsplit fractional
    // waveguide before any segment falls below a one-sample delay.
    blend = m.blend * std::clamp(samples - 4.1f, 0.f, 1.f);
    if (blend <= .0001f)
    {
        blend = 0;
        return;
    }
    length.set(std::clamp(.25f * samples, 1.01f, 254.f), ticks, !frames);
    const float throat = m.throat - .5f, tongue = m.tongue - .5f, lift = m.hyoid - .5f;
    // Mammal: pharyngeal outlet, tongue root, tongue blade, lips.
    // Bird: stiffer windpipe, adjustable cranial glottal entrance.
    float areas[] = {1.f, std::exp(g.bird ? -.23f * throat : -2.7f * throat + .6f * lift),
                     std::exp(g.bird ? -.35f * throat : -2.8f * tongue - .65f * lift),
                     g.bird ? std::exp(-2.2f * throat) : 1.f};
    for (int j = 0; j < 3; ++j)
    {
        float r = (areas[j] - areas[j + 1]) / (areas[j] + areas[j + 1]);
        reflection[j] = r;
        transmission[j] = std::sqrt(1 - r * r);
    }
}

void Airway::Tube::tick(unsigned head, float input, float returned) noexcept
{
    forward[0].write(input, head);
    backward[3].write(returned, head);
    for (int j = 0; j < 3; ++j)
    {
        float f = forward[j].read(length.value, head, frames);
        float b = backward[j + 1].read(length.value, head, frames);
        float r = reflection[j], t = transmission[j];
        forward[j + 1].write(t * f - r * b, head);
        backward[j].write(r * f + t * b, head);
    }
    frames = std::min(frames + 1, 256u);
    length.tick();
}

void Airway::set(const Anatomy& g, float fs, int ticks, bool first) noexcept
{
    first |= bird != g.bird;
    if (first)
    {
        head = used = 0;
        cavity = jet = 0;
    }
    bird = g.bird;
    // Delays use physical lengths, independent of the fundamental frequency.
    float scale = fs / (1000.f * speed);
    float pharynx = bird ? g.length : .35f * std::min(g.length, g.nose);
    early.set(std::clamp(pharynx * scale, 1.01f, 2045.f), ticks, first);
    shaped.set(g, (bird ? g.length : g.length - pharynx) * scale, ticks, first);
    loss = .998f - .164f * g.wall;
    if (bird)
    {
        // P is OEC pressure, W is beak flow times tracheal impedance Z.
        // C dP/dt = (2*incident - P - W)/Z, M dW/dt = Z*(P - R*W).
        // Trapezoidal scattering keeps the lumped load passive even for a
        // tiny chamber. No explicit time step limit at the beak resonance.
        float dt = .5f / fs;
        a = dt * speed * area(g.bore) / g.volume;
        b = dt * speed * 1000 * area(g.outlet) / (g.beak * area(g.bore));
        resistance = (.11f + .32f * g.wall) * std::sqrt(a / b);
        inverse = 1.f / ((1 + a) * (1 + b * resistance) + a * b);
        return;
    }
    oral.set(std::clamp(2 * (g.length - pharynx) * scale, 2.01f, 4092.f), ticks, first);
    nasal.set(std::clamp(2 * (g.nose - pharynx) * scale, 2.01f, 4092.f), ticks, first);
    // Orthonormal scattering in square-root area coordinates. The velum
    // apportions outlet area continuously, including complete oral/nasal isolation.
    float m = (1 - g.port) * area(g.outlet), n = g.port * area(g.bore);
    float total = 1 / (area(g.bore) + m + n);
    s0 = std::sqrt(area(g.bore) * total);
    s1 = std::sqrt(m * total);
    s2 = std::sqrt(n * total);
    lip = loss * (.97f - .14f * std::min(1.f, g.outlet / g.bore));
    nose = loss * .89f;
}

double Airway::response(double frequency) const noexcept
{
    // Evaluate the same fractional delay taps and junction as transmit().
    // At the source, outgoing = input + incoming. The return path therefore
    // appears as a closed-loop denominator, without simulating a vocal note.
    using Wave = std::complex<double>;
    double omega = 2 * std::numbers::pi * frequency;
    Wave sample = std::polar(1., -omega);
    auto delay = [&](double d)
    {
        double n = std::floor(d);
        return std::polar(1., -omega * n) * (1. + (d - n) * (sample - 1.));
    };
    Wave path = double(loss) * delay(early.value), back, out;
    // Cascade the reciprocal two-ports, then terminate the far end.
    Wave nearR{}, farR{}, across{};
    const double mix = shaped.blend;
    if (mix)
    {
        Wave d = delay(shaped.length.value);
        across = d;
        for (int j = 0; j < 3; ++j)
        {
            double r = shaped.reflection[j], t = shaped.transmission[j];
            Wave inverse = 1. / (1. - farR * r);
            nearR += across * across * r * inverse;
            across *= d * t * inverse;
            farR = d * d * (-r + t * t * farR * inverse);
        }
    }
    if (bird)
    {
        // Bilinear derivative at the integration midpoint.
        Wave s(0., std::tan(.5 * omega));
        Wave flow = double(b) / (s + double(resistance) * b);
        Wave pressure = (2. * a) / (s + double(a) * (1. + flow));
        out = pressure * flow;
        back = pressure - 1.;
        if (mix)
        {
            across = path * (1. - mix) + mix * double(loss) * across;
            Wave trans = across / (1. - mix * double(loss) * farR * back);
            return std::abs(trans * out / (1. - mix * double(loss) * nearR - trans * back * across));
        }
    }
    else
    {
        Wave m = -double(lip) * delay(oral.value);
        Wave oralPath = delay(.5 * oral.value);
        if (mix)
        {
            Wave trans = across / (1. + double(lip) * farR);
            m += mix * (nearR - double(lip) * trans * across - m);
            oralPath += mix * (trans - oralPath);
        }
        Wave n = -double(nose) * delay(nasal.value);
        Wave mouthGain = double(s1) * s1 / (1. + m), nasalGain = double(s2) * s2 / (1. + n);
        Wave common = (2. * s0) / (1. - 2. * (m * mouthGain + n * nasalGain));
        back = double(s0) * common - 1.;
        out = common * (mouthGain * oralPath + nasalGain * delay(.5 * nasal.value));
    }
    return std::abs(path * out / (1. - path * path * back));
}

float Airway::incoming() const noexcept
{
    float wave = downward.read(early.value, head, used);
    if (bird && shaped.blend)
        wave += shaped.blend * (shaped.back(head) - wave);
    return loss * wave;
}
float Airway::transmit(float outgoing) noexcept
{
    float incident = loss * upward.read(early.value, head, used);
    upward.write(outgoing, head);
    float reflected, radiated;
    if (bird)
    {
        if (shaped.blend)
            incident += shaped.blend * (loss * shaped.front(head) - incident);
        float p = ((1 + b * resistance) * (cavity + 2 * a * incident) - a * jet) * inverse;
        float w = (b * (cavity + 2 * a * incident) + (1 + a) * jet) * inverse;
        cavity = 2 * p - cavity;
        jet = 2 * w - jet;
        reflected = p - incident;
        if (shaped.blend)
            shaped.tick(head, outgoing, reflected);
        radiated = w;
    }
    else
    {
        float x = -lip * mouth.read(oral.value, head, used);
        float oralWave = mouth.read(.5f * oral.value, head, used);
        float exit = 0;
        if (shaped.blend)
        {
            exit = shaped.front(head);
            x += shaped.blend * (shaped.back(head) - x);
            oralWave += shaped.blend * (exit - oralWave);
        }
        float y = -nose * nares.read(nasal.value, head, used);
        float common = 2 * (s0 * incident + s1 * x + s2 * y);
        reflected = s0 * common - incident;
        radiated = s1 * oralWave + s2 * nares.read(.5f * nasal.value, head, used);
        if (shaped.blend)
            shaped.tick(head, s1 * common - x, -lip * exit);
        mouth.write(s1 * common - x, head);
        nares.write(s2 * common - y, head);
        oral.tick();
        nasal.tick();
    }
    downward.write(reflected, head);
    early.tick();
    ++head;
    used = std::min(4096u, used + 1);
    return radiated;
}

#include "Biomechanics.inc"

void AnimalBody::Reed::tune(float hz, float dt) noexcept
{
    float angle = 2 * pi * hz * dt;
    c = std::cos(angle);
    s = std::sin(angle);
    gain = std::min(.35f, .24f * angle + 65 * dt);
}

float AnimalBody::Reed::open(float growth, float offset, float phaseLag, float seed, float pads) noexcept
{
    // Supercritical Hopf normal form of a pressure-driven tissue mode.
    // Integrate its rotation exactly. Nonlinear damping limits excursion.
    float r2 = x * x + v * v;
    float radius = (1 + gain * growth) / (1 + gain * r2);
    float position = (c * x + s * v) * radius;
    v = (c * v - s * x) * radius + seed * gain;
    x = position;
    // The wave reaches the exit later. Jet separation occurs at the
    // narrower of the two margins. A collision transmits no negative air.
    float normal = std::max(0.f, offset + x - phaseLag * std::abs(v));
    if (pads <= 0)
        return normal;
    // In the purr regime the loaded margins stay in contact for most
    // of a cycle. Only the narrow peak of the displacement admits flow.
    // A tighter gap shortens the opening and sharpens the closure pulse.
    float contact = std::clamp(.977f - .095f * (offset - .44f), .79f, .998f);
    float lift = std::max(0.f, x - contact * std::sqrt(x * x + v * v) - .04f * std::abs(v));
    return normal + pads * (std::min(2.f, 22.f * lift) - normal);
}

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

void AnimalBody::articulation(Anatomy& g, float dt, float gape, float supply, bool start) noexcept
{
    float frame = 16 * factor * dt;
    if (start)
    {
        whistle = {};
        extension = jetFlow = 0;
        chamber = g.volume;
        breathing = 0;
        direction = 1;
    }
    // Two phases of one breath. Air speed falls towards zero at the
    // turnarounds and the signed pressure gradient then reverses.
    float breath = 1;
    if (g.cycle > .001f)
    {
        float phase = breathing < .48f ? breathing / .48f : 1 + (breathing - .48f) / .52f;
        float wave = std::tanh(4.4f * std::sin(pi * phase));
        float depth = std::min(1.f, g.cycle / .32f);
        breath += depth * (wave - 1);
        breathing += frame / std::max(.32f, g.cycle);
        breathing -= std::floor(breathing);
    }
    else
        breathing = 0;
    driveSign = std::clamp(12 * breath, -1.f, 1.f);
    if (start)
        direction = driveSign;
    directionStep = (driveSign - direction) / (16 * factor);
    supply *= std::abs(breath);
    pressure = start ? supply : pressure + (1 - std::exp(-frame / .004f)) * (supply - pressure);

    if (g.bird)
    {
        if (g.tune > .0001f)
        {
            float volume = Airway::matchedVolume(g, primary, 1 / dt);
            float targetVolume = g.volume + g.tune * (volume - g.volume);
            // Finite hyoid movement prevents instantaneous cavity jumps.
            chamber += (start ? 1.f : 1 - std::exp(-frame / .021f)) * (targetVolume - chamber);
            g.volume = chamber;
        }
        else
            chamber = g.volume;
    }
    else if (g.drop > .0001f || extension > .001f)
    {
        // One retraction adds the same distance to both complete paths.
        float effort = std::clamp(pressure * .0007f, 0.f, 1.f);
        float aim = g.drop * effort * (.65f + .35f * gape);
        extension += (1 - std::exp(-frame / (aim > extension ? .115f : .17f))) * (aim - extension);
        g.length += extension;
        g.nose += extension;
    }
    jetPitch = 0;
    jetDepth = g.bird ? 0 : g.whistle;
    if (jetDepth <= .0001f)
    {
        jetDepth = jetFlow = 0;
        whistle = {};
        return;
    }
    // Jet transit time sets an independent upper frequency. The fraction
    // of pressure converted to jet speed and the length are design values.
    // Tracking models actively shortening the jet with increasing tension.
    float speed = .74f * std::sqrt(2 * pressure / Airway::density);
    float tracking = std::pow(std::clamp(primary / g.naturalHz(), .25f, 4.f), g.follow);
    float frequency = (.75f / 1.75f) * 1000 * speed * tracking / g.jetLength;
    // Attraction near an odd quarter-wave resonance, with a smooth
    // capture range. The acoustic return also perturbs each cycle below.
    float spacing = 175000.f / g.length;
    float delta = spacing * (std::floor(frequency / spacing) + .5f) - frequency;
    float distance = delta / (.19f * spacing);
    frequency += .90f * g.feedback * delta * std::exp(-distance * distance);
    jetPitch = std::clamp(frequency, 0.f, .39f / (dt * factor));
    whistle.tune(jetPitch, dt);
    jetGrowth = std::clamp((pressure - 520) * .0012f, -.75f, 1.1f);
    jetRate = 1 - std::exp(-dt / .005f);
}

float AnimalBody::airJet(float w, float back, float seed) noexcept
{
    // Mean volume flux supplies energy. With no flow, the upper voice
    // cannot sustain itself. Its excitation enters the same tract as F0.
    jetFlow += jetRate * (w - jetFlow);
    float force = std::clamp(back / (120.f + jetFlow), -1.f, 1.f);
    whistle.open(jetGrowth, 0, 0, seed + .045f * geometry.feedback * force);
    float modulated = jetFlow + .09f * (w - jetFlow);
    return 1.46f * jetDepth * modulated * whistle.x;
}

void AnimalBody::configure(const Anatomy& next, float inv, float hz, float pressureScale, float gape,
                           float closure, bool first) noexcept
{
    if (first)
    {
        running = false;
        mix = 0;
    }
    if (!running && next.mix == 0)
        return;
    bool start = !running || geometry.bird != next.bird;
    if (start)
    {
        mean = flow = smooth = 0;
        reeds[0] = {};
        reeds[1] = {-.024f, .047f};
        factor = inv >= 1.f / 36000 ? 4 : inv >= 1.f / 65000 ? 2 : 1;
        filter[0].design(.517638f, factor);
        filter[1].design(.707107f, factor);
        filter[2].design(1.931852f, factor);
        geometry = next;
        // When switching anatomy retain the original envelope and fade in the new tract.
        mix = first ? next.mix : 0;
        running = true;
    }
    target = next.mix;
    mixStep = std::clamp(target - mix, -220 * inv, 220 * inv);
    float dt = inv / factor;
    float k = start ? 1.f : 1 - std::exp(-16 * inv / .009f);
    for (auto member :
         {&Anatomy::fold,    &Anatomy::stress,    &Anatomy::gap,    &Anatomy::pressure, &Anatomy::damping,
          &Anatomy::lock,    &Anatomy::length,    &Anatomy::bore,   &Anatomy::outlet,   &Anatomy::nose,
          &Anatomy::port,    &Anatomy::volume,    &Anatomy::beak,   &Anatomy::wall,     &Anatomy::feedback,
          &Anatomy::twin,    &Anatomy::interval,  &Anatomy::motion, &Anatomy::pads,     &Anatomy::cycle,
          &Anatomy::whistle, &Anatomy::jetLength, &Anatomy::follow, &Anatomy::drop,     &Anatomy::tune,
          &Anatomy::head,    &Anatomy::angle})
        geometry.*member += k * (next.*member - geometry.*member);
    geometry.muscles = next.muscles;
    auto g = geometry;
    float jaw = g.motion * (gape - .5f);
    g.outlet *= 1 + .84f * jaw;
    if (g.bird)
        g.volume *= 1 - .62f * jaw;
    float supply = 1000 * g.pressure * std::clamp(pressureScale, 0.f, 1.8f);
    float f = g.pressurePitch(.001f * (start ? supply : pressure));
    primary = std::clamp(f * std::pow(std::max(1.f, hz) / f, g.lock), 8.f, .38f / inv);
    if (start)
        biomechanical = false;
    if (next.muscles.blend > 0 || biomechanical)
    {
        bool onset = !biomechanical;
        muscles.set(g, 16 * inv, dt, primary, closure, gape, onset, start);
        biomechanical = next.muscles.blend > 0 || muscles.fraction() > .0001f;
    }
    articulation(g, dt, gape, supply, start);
    tract.set(g, 1 / dt, 16 * factor, start);
    if (!biomechanical || muscles.fraction() < 1)
    {
        reeds[0].tune(primary, dt);
        reeds[1].tune(std::min(primary * std::exp2(g.interval / 12), .4f / inv), dt);
    }

    // Approximate maximum lateral excursion scales with tissue length.
    float swing = g.fold * (g.bird ? .023f : .018f);
    gap = std::clamp(g.gap / swing - .36f * closure * g.motion, -.85f, 5.f);
    threshold = 160 + 780 * g.damping + 180 * std::abs(gap - .44f);
    lag = .07f + .24f * g.damping;
    // Bernoulli flow through area 2*L*halfGap, discharge coefficient .68.
    // The output of the solve is Z*U. Convert it back to mL/s for the meter.
    slit = .68f * 2 * g.fold * swing / area(g.bore) * impedance * std::sqrt(2.f / Airway::density);
    volumeScale = area(g.bore) / impedance;
    meterRate = 1 - std::exp(-60 * dt);
    dc = 1 - std::exp(-2 * pi * 14 * dt);
    // For a circular outlet, ka = 1 at c / (pi * diameter). Use a first
    // order radiation approximation around that corner. Normalise at the
    // note frequency to avoid losing the low register in the playback mix.
    float diameter =
        g.bird ? g.outlet : std::sqrt((1 - g.port) * g.outlet * g.outlet + g.port * g.bore * g.bore);
    field.set(g.head, diameter, g.angle, 1 / dt, start);
    float corner = std::min(.125f / dt, 1000 * Airway::speed / (pi * diameter));
    colour = 1 - std::exp(-2 * pi * corner * dt);
    float ratio = corner / std::max(80.f, primary);
    radiation = std::min(15.f, std::sqrt(1 + ratio * ratio)) / std::sqrt(1 - colour);
    sourceTrim = g.bird ? .33f : std::clamp(16.f / g.fold, 1.f, 1.65f);
    // Musical level compensation only. Never feed this into the flow or
    // tissue equations. Leave directional attenuation audible at every angle.
    if (g.bird)
        sourceTrim /= 1 + 2.4f * g.tune * g.tune;
    else
        sourceTrim *=
            (1 + 7 * g.pads * g.pads * std::min(1.f, 48 / primary)) / (1 + 2.3f * g.whistle + .001f * g.drop);
}

float AnimalBody::process(float noise, float air, float injection) noexcept
{
    float out = 0;
    const auto& g = geometry;
    for (int tick = 0; tick < factor; ++tick)
    {
        float back = tract.incoming();
        direction += directionStep;
        float supply = std::clamp(pressure - 2 * g.feedback * back * direction, 0.f, 9500.f);
        float seed = .004f * noise * std::min(1.f, pressure * .002f);
        float amount = biomechanical ? muscles.fraction() : 0;
        float w = 0;
        if (amount < 1)
        {
            float growth = std::clamp((supply - threshold) * .00135f, -.9f, 1.65f);
            float open = reeds[0].open(growth, gap, lag, seed, g.bird ? 0.f : g.pads);
            if (g.bird)
            {
                float right = reeds[1].open(growth, gap, lag, -seed);
                open += g.twin * (right - open);
            }
            // w = slit*opening*sqrt(P - w). Rationalise the positive root.
            float h = slit * open;
            w = h > 0 ? 2 * supply * h / (std::sqrt(h * h + 4 * supply) + h) : 0;
        }
        if (biomechanical)
        {
            float flux = muscles.tick(supply, g.feedback * back * direction, noise, slit);
            w += amount * (flux - w);
        }
        flow += meterRate * (w * volumeScale - flow);
        // The turbulent jet originates at the slit. The tract colours the
        // air noise too, and a sealed slit cannot drive it.
        float turbulence = noise * air * .085f * w * std::min(1.f, supply * .001f);
        float jet = jetDepth ? airJet(w, back, seed) : 0;
        float y = tract.transmit(std::clamp(
            back + direction * w + turbulence + direction * jet + 32 * injection, -12000.f, 12000.f));
        // Far-field radiation follows volume acceleration. A band-limited
        // differentiator and a separate DC blocker preserve low rumble notes.
        mean += dc * (y - mean);
        smooth += colour * (y - smooth);
        out = .00046f * (y - mean) + radiation * .00181f * (y - smooth);
        out = field.project(out);
        if (factor > 1)
            for (auto& section : filter)
                out = section.filter(out);
    }
    if (mixStep > 0)
        mix = std::min(target, mix + mixStep);
    else if (mixStep < 0)
        mix = std::max(target, mix + mixStep);
    if (mix == 0 && target == 0)
        running = false;
    out *= sourceTrim;
    return out / (1 + .26f * std::abs(out));
}
} // namespace helio::fauna
