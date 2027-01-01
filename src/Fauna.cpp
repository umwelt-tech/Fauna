#include "Fauna.h"
#include <bit>
#include <cstring>
#include "AnatomyData.h"
#include <numbers>

namespace helio::fauna
{
alignas(64) static float helio_folds[3][bands][shapes][length];
void prepareFolds()
{
    static_assert(sizeof(helio_folds) == AnatomyData::Folds_binSize);
    // BinaryData is byte-aligned. Copy once before starting audio.
    static const auto* loaded = std::memcpy(helio_folds, AnatomyData::Folds_bin, sizeof(helio_folds));
    (void)loaded;
}
namespace
{
constexpr float pi = std::numbers::pi_v<float>;
constexpr float concert = 261.6255653f;
struct Knot
{
    float time;
    Gesture value, tangent;
};
#include "../sound/Calls.inc"
static_assert(std::size(animals) == count);

inline float unit(float x) noexcept
{
    return std::clamp(x, 0.f, 1.f);
}
inline float lerp(float a, float b, float x) noexcept
{
    return a + x * (b - a);
}
inline float ratio(float semis) noexcept
{
    return std::exp2(semis * (1.f / 12.f));
}
inline float wrap(float x) noexcept
{
    return x - std::floor(x);
}
inline float sine(float x) noexcept
{
    // Parabolic approximation with a correction term. Only used for
    // sub-audio and pressure modulation, never for source generation.
    x = 2 * wrap(x) - 1;
    const float y = 4 * x * (std::abs(x) - 1.f);
    return y * (.775f + .225f * std::abs(y));
}
inline float cubic(const float* p, float t) noexcept
{
    const float m = p[2] - p[0], n = p[3] - p[1], d = p[2] - p[1];
    return p[1] + .5f * t * (m + t * (6 * d - 2 * m - n + t * (n + m - 4 * d)));
}
inline float lane(const float* path, float position) noexcept
{
    const float u = unit(position) * (handles - 1);
    const int i = std::min(handles - 2, int(u));
    float x = u - i;
    return lerp(path[i], path[i + 1], x * x * (3 - 2 * x));
}
using Fields = std::array<float, 7>;
} // namespace

std::array<Region, 4> pages() noexcept
{
    return {{{helio_folds, sizeof(helio_folds)},
             {knots, sizeof(knots)},
             {animals, sizeof(animals)},
             {fieldData(), fieldBytes()}}};
}

const Call& animal(int id) noexcept
{
    return animals[std::clamp(id, 0, count - 1)];
}
Gesture gesture(int id, float position) noexcept
{
    const Call& c = animal(id);
    position = unit(position);
    const auto* start = knots + c.first;
    const auto* end = start + c.size - 1;
    const auto* b =
        std::upper_bound(start + 1, end, position, [](float x, const Knot& k) { return x < k.time; });
    const auto* a = b - 1;
    float d = b->time - a->time, t = (position - a->time) / d;
    float u = t * t * (3 - 2 * t), m = (1 - t) * (1 - t) * t * d, n = (t - 1) * t * t * d;
    auto av = std::bit_cast<Fields>(a->value), bv = std::bit_cast<Fields>(b->value);
    auto as = std::bit_cast<Fields>(a->tangent), bs = std::bit_cast<Fields>(b->tangent);
    for (std::size_t i = 0; i < av.size(); ++i)
        av[i] = lerp(av[i], bv[i], u) + m * as[i] + n * bs[i];
    return std::bit_cast<Gesture>(av);
}

Gesture design(const Controls& s, float pos) noexcept
{
    auto a = gesture(s.species, pos);
    if (s.cross > 0)
    {
        auto b = gesture(s.borrow, pos);
        // Preserve the original interval between two exciters. A single-voice
        // melody can control both folds without extinguishing the second one.
        const float pitch = lerp(a.pitch, b.pitch, s.cross);
        a.other += pitch - a.pitch;
        a.pitch = pitch;
        a.level = lerp(a.level, b.level, s.cross);
        a.gape = lerp(a.gape, b.gape, s.cross);
        a.wind = lerp(a.wind, b.wind, s.cross);
        a.edge = lerp(a.edge, b.edge, s.cross);
    }
    const float pitch = a.pitch * s.contour + (s.pitch ? lane(s.pitch, pos) : 0);
    a.other += pitch - a.pitch;
    a.pitch = pitch;
    if (s.strength)
        a.level *= lane(s.strength, pos);
    a.gape = unit(a.gape + s.aperture);
    return a;
}

void Voice::Shape::set(int source, float force, float hzNorm) noexcept
{
    // Only the lower bank is audible at the boundary. Start introducing the
    // next bank once its highest harmonic fits inside the usable band.
    float room = std::max(1.f, .414f / std::max(1.e-7f, hzNorm));
    int exponent = std::min(bands - 1, std::ilogb(room));
    int lower = std::max(0, exponent - 1);
    float x = unit(force) * (shapes - 1);
    int i = std::min(shapes - 2, int(x));
    mix = x - i;
    a = &helio_folds[source][lower][i];
    b = &helio_folds[source][exponent][i];
    band = unit((room / float(1 << exponent) - 1.f) * 2.55f);
}
float Voice::Shape::lookup(float phase) const noexcept
{
    const float position = phase * period;
    int index = int(position);
    const float t = position - index;
    index &= period - 1;
    auto read = [&](const float(*table)[length])
    {
        const auto* p = table[0] + index;
        return lerp(cubic(p, t), cubic(table[1] + index, t), mix);
    };
    if (band >= 1)
        return read(b);
    if (a == b || band <= 0)
        return read(a);
    return lerp(read(a), read(b), band);
}
void Voice::Osc::set(int source, float effort, float step, bool first, float margin) noexcept
{
    frequency.set(step, first);
    current = target;
    target.set(source, effort, std::max(step, frequency.value) * margin);
    if (first || current.a == nullptr)
        current = target;
}
float Voice::Osc::render(float t) const noexcept
{
    return lerp(current.lookup(phase), target.lookup(phase), t);
}
float Voice::Osc::warped(float t, float skew) const noexcept
{
    // Redistribute time inside the period. Monotonic for |skew| < 1/(2 pi).
    // The phase accumulator still completes each cycle at the requested F0.
    const float p = wrap(phase + skew * sine(phase));
    return lerp(current.lookup(p), target.lookup(p), t);
}
bool Voice::Osc::advance(float detune) noexcept
{
    float next = phase + std::clamp(frequency.get() * detune, .0000001f, .45f);
    phase = next >= 1.f ? next - 1.f : next;
    return next >= 1.f;
}
void Voice::Mode::set(float normalised, float q, float volume, bool first) noexcept
{
    float g = std::tan(pi * std::clamp(normalised, .00008f, .423f));
    frequency.set(g, first);
    loss.set(1.f / q, first);
    gain.set(volume * unit((.49f - normalised) * 12), first);
}
float Voice::Mode::run(float drive) noexcept
{
    // Trapezoidal SVF. Normalise the band-pass gain at its moving centre.
    const float g = frequency.get(), k = loss.get();
    const float bp = (a + g * (drive - b)) / (1 + g * (g + k));
    a = 2 * bp - a;
    b += 2 * g * bp;
    return k * gain.get() * bp;
}
float Voice::uniform() noexcept
{
    random ^= random << 13;
    random ^= random >> 17;
    random ^= random << 5;
    return float(int32_t(random)) * (1.f / 2147483648.f);
}
void Voice::reset() noexcept
{
    // Do not clear the entire tube when stealing a voice. Its logical length
    // starts at zero. The reader sees silence until a cell has been written.
    index = -1;
    previousL = previousR = releaseL = releaseR = fade = 0;
    meter = {};
    expanded = false;
}
void Voice::choose(float variation) noexcept
{
    levelFactor = 1 + variation * .128f * uniform();
    speed = 1 + variation * .15f * uniform();
    shift = variation * .81f * uniform();
    angle = variation * .101f * uniform();
    factor = 1 + variation * .091f * uniform();
}

float Voice::tract(float pressure) noexcept
{
    // Negative reflection at the open end gives quarter-wave resonances.
    // Delay reads use convex weights, including during tongue movement.
    float d = std::clamp(delay.get(), 1.f, float(ringSize - 2));
    int n = int(d);
    unsigned i = (cursor - unsigned(n)) & (ringSize - 1);
    float a = written >= unsigned(n) ? tube[i] : 0.f;
    float b = written > unsigned(n) ? tube[(i - 1) & (ringSize - 1)] : 0.f;
    float y = lerp(a, b, d - n);
    reflected += .84f * (y - reflected);
    float r = reflection.get();
    float u = (1 - r) * pressure - r * reflected;
    tube[cursor] = u;
    cursor = (cursor + 1) & (ringSize - 1);
    written = std::min(written + 1u, unsigned(ringSize));
    return u;
}

void Voice::update(const Controls& s, float frequency, float inv, float velocity, uint32_t seed,
                   bool released) noexcept
{
    if (s.song.enabled && (s.song.focus > 0 || s.song.field.mix > 0 || expanded))
    {
        if (!expanded)
        {
            pitchFocus.reset();
            imprint.reset();
        }
        advance<true>(s, frequency, inv, velocity, seed, released);
        expanded = imprint.enabled() || pitchFocus.enabled();
    }
    else
    {
        expanded = false;
        advance<false>(s, frequency, inv, velocity, seed, released);
    }
}

template <bool fieldOn>
void Voice::advance(const Controls& s, float frequency, float inv, float velocity, uint32_t seed,
                    bool released) noexcept
{
    const auto& c = animal(s.species);
    const auto& donor = animal(s.borrow);
    bool initial = index != s.species || singing != s.song.enabled;
    singing = s.song.enabled;
    if (initial)
    {
        if (index >= 0)
        {
            releaseL = previousL;
            releaseR = previousR;
            fade = 1;
        }
        index = s.species;
        perturbation = rib = 0;
        if constexpr (fieldOn)
        {
            pitchFocus.reset();
            imprint.reset();
        }
        mechanism = c.primary;
        position = std::min(.985f, s.start);
        silence = 0;
        iteration = 0;
        finished = false;
        random = (seed ^ (0x98db4019u * unsigned(index + 1))) | 1u;
        for (auto& o : osc)
            o.phase = unit(.5f + .498f * uniform());
        reflected = noise1 = noise2 = radiated = body = 0;
        cursor = written = 0;
        for (auto& m : modes)
            m.a = m.b = 0;
        drift = instability = flutter = last = 0;
        previousEffort = returnFlow = regime = loadMix = 0;
        sac.a = sac.b = 0;
        chest.a = chest.b = 0;
        loaded = c.cavity > 0;
        rotor = tooth = throb = 0;
        shakePhase = .47f + .41f * uniform();
        chaos = .53f + .115f * uniform();
        choose(s.variation);
    }
    constexpr float control = float(block);
    float dt = inv * control;
    highPass = 87.96f * inv;
    fadeStep = 561.f * inv;
    float duration = lerp(c.seconds, donor.seconds, s.cross);
    float playback = std::clamp(s.rate * speed, .1f, 6.f);
    SongFrame phrasing;
    Gesture sustained{};
    if (singing)
    {
        phrasing = singer.move(s, c, sustained, frequency, dt, velocity, seed, released, initial);
        if constexpr (fieldOn)
        {
            const float bend = imprint.bend(s, phrasing, dt, released, initial);
            sustained.pitch += bend;
            sustained.other += bend;
            phrasing.variation += bend;
        }
        position = .5f * (1 + phrasing.throat);
        silence = 0;
        finished = false;
        skew.set(.067f * phrasing.closure, initial);
        freedom = phrasing.flutter;
    }
    else if (s.behaviour == Scan)
    {
        position = initial ? s.scan : lerp(float(position), unit(s.scan), std::min(1.f, 168 * dt));
        silence = 0;
        finished = false;
    }
    else if (silence > 0)
    {
        silence -= dt * playback;
        if (silence <= 0)
        {
            if (released || s.behaviour == Once)
                finished = true;
            else
            {
                choose(s.variation);
                ++iteration;
                position = 0;
                rotor = tooth = 0;
            }
        }
    }
    else if (!finished)
    {
        if (!initial)
            position += dt * playback / duration;
        if (s.behaviour == Hold && !released)
            position = std::min(position, double(lerp(c.sustain, donor.sustain, s.cross)));
        if (position >= 1)
        {
            position = 1;
            if (s.behaviour == Once || released)
                finished = true;
            else
                silence = std::max(.002f, s.gaps * lerp(c.rest, donor.rest, s.cross));
        }
    }

    auto g = singing ? sustained : design(s, float(position));
    if (finished || silence > 0)
        g.level = 0;
    if (initial)
        drive = s.pressure;
    drive += std::min(1.f, dt * 110.f) * (s.pressure - drive);
    if (singing)
        drive = phrasing.drive;
    float force = unit((drive - .10f) * .59f + .18f * (velocity - .54f));
    float gape = unit(g.gape + angle + .16f * (force - .53f));
    float tension = c.effort + g.edge + .39f * (force - .53f) + s.colour * .32f;
    float texture = c.noise + g.wind;
    // Correlated drift, glottal jitter and amplitude flutter have separate
    // time constants. The innovations scale with the control period.
    auto diffuse = [&](float& value, float rate)
    {
        float k = std::min(.96f, dt * rate);
        value += std::sqrt(k * (2.f - k)) * uniform() - k * value;
    };
    diffuse(drift, 42);
    diffuse(instability, 754);
    diffuse(flutter, 123);
    float motion = s.rough * c.jitter;
    // Finite difference of the effort trajectory, independent of the
    // species' output trim and scaled to a one-millisecond time window.
    float attack = unit(std::abs(g.level - previousEffort) * .001f / dt);
    previousEffort = g.level;
    float edge = unit(1.f - g.level);
    float stress = std::min(1.5f, motion * (.34f + .63f * g.level + .16f * attack));
    float irregular = unit((c.noise - .09f) * 2.54f) * stress;
    shock = std::min(.71f, irregular * .92f);
    breathMod = std::min(.84f, motion * 1.57f);
    tension += (.092f * flutter + .051f * instability) * stress + (force - .51f) * .224f * g.level;
    texture *= 1 + .87f * edge + .38f * stress;
    float jitter = motion * (1.28f * drift + (.92f + 1.62f * irregular + .48f * edge) * instability);
    const float offset = singing ? 0.f : shift;
    float root = frequency * (s.tuned || singing ? 1.f : c.home / concert);
    if (singing)
    {
        // Keep the animal's irregular air and glottal effort, but leave
        // intonation and the onset to the singer's independent clock.
        jitter = 0;
        texture *= 1.f - .28f * phrasing.closure;
        shock *= .71f;
    }
    float hz = root * ratio(g.pitch + jitter + offset);
    // Let the acoustic load feed back on the exciter. A moving side
    // cavity stores and returns pressure. Near its resonance the two
    // whale profiles can also cross a fold in a bistable frequency law.
    // This is an intentionally reduced source-load model, not a fit of
    // two anatomical folds. No physiological dimensions are assumed.
    if (loaded)
    {
        float resonance = c.cavity * ratio(-s.size + shift * .36f + 4.3f * (.5f - gape));
        float proximity = (hz - resonance) / std::max(1.f, resonance);
        float strength = unit(s.rough * (.63f + .37f * force));
        float distance = 1.f / (1.f + 43.f * proximity * proximity);
        loadMix = c.loading * strength * (.46f + .54f * distance);
        sac.set(resonance * inv, 5.7f, 1, initial);
        if (c.jump > 0)
        {
            float bias = std::clamp(3.21f * proximity + force * .38f - .19f, -.98f, .98f);
            if (initial || g.level <= .005f)
                regime = bias > 0 ? 1.f : -1.f;
            float derivative = regime * (1.f - regime * regime) + bias;
            regime = std::clamp(regime + std::min(.19f, 347.f * dt) * derivative, -1.36f, 1.36f);
            float change = c.jump * strength * (.55f * regime + .34f * distance * instability);
            if (singing)
            {
                // Register changes survive as a pulse-shape transition. The
                // change of regime must not force an abrupt jump in note.
                tension += .086f * change;
            }
            else
            {
                hz *= ratio(change);
                jitter += change;
            }
            shock = unit(shock + .23f * distance * strength);
            tension += .22f * distance * strength * throb;
        }
    }
    // Keep the call expression intact. Rounding the second oscillator noise
    // term separately changes existing duet renders on FMA targets.
    float other =
        singing ? root * ratio(g.other + s.tuning)
                : root * ratio(g.other + shift + s.tuning + motion * (.9f * flutter - .61f * instability));
    float h = hz * inv, h2 = other * inv;
    float amp = g.level * c.output * levelFactor * (.45f + force) *
                std::clamp(1 + motion * .29f * flutter, .37f, 1.61f);
    if (singing)
    {
        amp *= phrasing.gain * (1 + .11f * phrasing.closure);
        if (c.primary >= Tooth && c.primary < Wing)
            amp *= c.primary == Tick ? .41f : c.primary == Tooth ? .94f : .53f;
    }
    // Below the pressure knee the flow dies away smoothly.
    float airValve = unit(drive * 2.83f);
    amp *= airValve * airValve * (3 - 2 * airValve);
    // At extreme transpositions, fade a partial out before Nyquist. Avoid
    // collapsing a whole top octave onto a single fixed pitch.
    float high = unit((.44f - h) * 14);
    float high2 = unit((.44f - h2) * 14);
    float partner = unit(g.balance * s.split + std::max(0.f, s.split - 1));
    if (mechanism >= Tooth)
        partner = 0;
    float l = (1 - partner) * high, r = partner * high2;
    float pair = r / std::max(.00001f, l + r);
    amp *= (l + r) * (1 + .96f * pair * (1 - pair));
    float primaryStep = std::clamp(h, .000001f, .439f);
    float otherStep = std::clamp(h2, .000001f, .439f);
    int src = c.primary == Wing ? Fold : std::min(c.primary, int(Pulse));
    const float margin = singing ? 1.05f + .43f * std::abs(phrasing.closure) : 1.f;
    osc[0].set(src, tension, primaryStep, initial, margin);
    osc[1].set(c.secondary,
               mechanism == Syrinx && c.secondary == Fold ? .96f - .48f * partner : tension * .84f, otherStep,
               initial, margin);
    interpolate = 0;
    paired = pair > .0001f || blend.value > .0001f;
    blend.set(pair, initial);
    level.set(amp, initial);
    wind.set(std::min(2.7f, texture * s.air * (1.13f - .31f * force)), initial);
    width.set(s.width, initial);
    sub.set(std::min(.86f, s.rough * c.depth), initial);
    link.set(s.coupling, initial);
    float bandwidth = (844.f + 1230.f * gape + .32f * c.home) * inv;
    noiseTilt.set(1 - std::exp(-2 * pi * bandwidth), initial);
    bool wings = mechanism >= Tooth;
    const float tractScale = ratio(shift * .36f - s.size + (gape - .5f) * 5.35f);
    const float transfer = wings ? hz / c.home : 1;
    float tubeHz = c.tube * transfer * tractScale * inv;
    delay.set(std::clamp(.5f / tubeHz, 1.f, float(ringSize - 2)), initial);
    reflection.set(c.reflection * (1.09f - .18f * gape), initial);
    // Closing the jaw favours low resonances even before the intensity
    // drops. The aperture and pressure gestures are independent.
    float open = unit(.63f * g.level + .7f * gape + .31f * (force - .55f) - .145f);
    float shade = c.shading * (1.f - open);
    direct.set(c.direct * (1.f - .83f * shade), initial);
    for (int i = 0; i < 3; ++i)
    {
        float stretch = ratio((gape - .5f) * (i == 0 ? 5.6f : i == 1 ? -1.72f : -3.1f));
        float f = c.resonance[i] * inv * tractScale * stretch * transfer;
        if (singing && !wings && i == 0)
            f *= phrasing.tract;
        float radiate = i == 0 ? 1 - .17f * s.colour : 1 + .53f * s.colour;
        float gain = i == 0 ? 1.f + .26f * shade : 1.f - .94f * shade;
        modes[i].set(f, c.q[i], c.gain[i] * radiate * gain, initial);
    }
    if (singing)
    {
        // A second radiation path from the vibrating body. Excite it with
        // the current source waveform before adding turbulent noise. This
        // retains a pitch cue where the throat strongly favours overtones.
        const float weight = std::clamp(s.song.body, 0.f, 1.6f);
        if constexpr (fieldOn)
        {
            pitchFocus.set(s.song.focus, inv, primaryStep, initial, phrasing.release);
            imprint.move(s, g, phrasing, inv, primaryStep, high * airValve * airValve * (3 - 2 * airValve),
                         force, s.air, tension, flutter, seed, released, initial);
        }
        const float bodyGain = phrasing.radiation * (.48f + .79f * weight);
        chest.set(primaryStep, 3.94f, bodyGain, initial);
        const float shape = std::clamp(tractScale, .24f, 4.2f);
        const float size = std::max(25.f, c.tube * shape);
        voiceBox.set(inv, size, phrasing.side * shape, gape, phrasing.passage, phrasing.throat,
                     weight * (1.18f + .62f * c.noise), initial);
    }
    float motor = c.shake;
    if (mechanism == Tick)
        motor = 8.5f + 134.f * gape * gape;
    float pulses = motor * std::clamp(1 + motion * (.163f * flutter + .13f * drift), .57f, 1.86f) * factor;
    step.set(motor < 0 ? -motor * primaryStep : std::min(.4f, pulses * inv), initial);
    ripple.set(motor < 0 ? .85f * motion : .44f * motion, initial);
    meter = {float(position), hz,   other,   amp,       pair,     gape,    jitter + shift,
             iteration,       root, s.cross, s.contour, s.tuning, s.split, playback};
    // The physical source follows the same performance clock as the gesture.
    // Use the measured air supply once here, not the synthetic texture noise.
    if (!initial && organ.active() && organ.syrinx() != s.anatomy.bird)
    {
        releaseL = previousL;
        releaseR = previousR;
        fade = 1;
    }
    organ.configure(s.anatomy, inv, hz, drive, gape, singing ? phrasing.closure : 0.f, initial);
    if (organ.active())
    {
        meter.organHz = organ.pitch();
        meter.organFlow = organ.audibleFlow();
        meter.jetHz = organ.jetHz();
        meter.tissueHz = organ.mechanical() ? organ.tissue().measured() : 0;
        meter.glottisArea = organ.mechanical() ? organ.tissue().areaMM2() : 0;
        meter.tissueLength = organ.mechanical() ? organ.tissue().length() : 0;
        meter.contactRatio = organ.mechanical() ? organ.tissue().contact() : 0;
        meter.extension = organ.extensionMM();
        meter.chamber = organ.chamberML();
        meter.organPressure = organ.lungKPa();
        if (organ.amount() >= .5f)
            meter.hz = meter.organHz;
    }
    if (singing)
    {
        meter.singing = true;
        meter.carrier = root * ratio(phrasing.tune);
        meter.drift = phrasing.variation;
        meter.vibrato = phrasing.vibrato;
        meter.flow = phrasing.drive;
        meter.closure = phrasing.closure;
        meter.tension = unit(tension);
        meter.bend = phrasing.breath;
        meter.attack = phrasing.attack;
        meter.exit = phrasing.release;
        if constexpr (fieldOn)
        {
            meter.fieldPosition = imprint.position();
            meter.fieldPulse = imprint.pulse();
            meter.fieldMix = imprint.amount();
        }
    }
}

float Voice::impulse(float rnd) noexcept
{
    // Wing motion, tooth impacts, tymbal buckling and echo events. A strike
    // between samples is split across both, preserving area and centroid.
    const float motor = step.get();
    const float irregular = ripple.get();
    float before = rotor;
    rotor += motor * (1.f + irregular * .23f * rnd);
    const float weight = sub.get();
    const float v = singing ? osc[0].frequency.value : osc[0].frequency.get();
    float sound = last;
    last = 0;
    auto click = [&](float where, float amp)
    {
        if (before < where && rotor >= where)
        {
            const float mu = (where - before) / (rotor - before);
            sound += amp * (1 - mu);
            last += amp * mu;
        }
    };
    switch (mechanism)
    {
    case Tooth:
    {
        // File against scraper. During a wing closure the impulse rate
        // starts high and relaxes towards the resonance of the wing.
        float closure = unit(rotor / .529f);
        float y = 4 * closure * (1 - closure);
        float stepSize = v * (1.047f - .095f * closure + .026f * rnd);
        tooth += stepSize;
        if (tooth >= 1)
        {
            tooth -= 1;
            float mu = 1.f - tooth / stepSize;
            float amp = (y + .31f * y * y) * (1 + weight * rnd * .32f);
            sound += amp * (1 - mu);
            last += amp * mu;
        }
        break;
    }
    case Rasp:
        // Individual groups of teeth excite a broader, noisy resonator.
        sound = rnd * std::max(0.f, 1.f - 2.3f * rotor);
        break;
    case Tymbal:
        // Two alternating tymbals. Inward rib buckling is stronger than
        // the return click. Each series feeds the same abdominal resonator.
        for (float side : {0.f, .483f})
        {
            click(side + .015f, .76f);
            click(side + .043f, .91f);
            click(side + .070f, 1.f);
            click(side + .099f, .83f);
            click(side + .206f, -.38f);
            click(side + .336f, -.29f);
        }
        break;
    default:
        click(.17f, 1.f);
        break;
    }
    if (rotor >= 1.f)
    {
        rotor -= 1.f;
        tooth = 0;
    }
    float area = .1f / std::clamp(v, .008f, .38f);
    return sound * (mechanism == Rasp ? 1.f : mechanism == Tooth ? 4.1f * area : 3.74f * area);
}

Stereo Voice::next(float injection) noexcept
{
    return expanded ? sample<true>(injection) : sample<false>(injection);
}

template <bool fieldOn> Stereo Voice::sample(float injection) noexcept
{
    if (index < 0)
        return {};
    const float oldPhase = osc[0].phase;
    float noise = uniform(), excitation = 0;
    float ratio = blend.get(), amount = link.get();
    bool impacts = mechanism >= Tooth && mechanism < Wing;
    float cross = 0, flutterAM = 1, periodic = 0;
    const float contact = singing ? skew.get() : 0.f;
    if (impacts)
    {
        excitation = impulse(noise);
        if (singing)
        {
            // A click, file or tymbal is not a glottis. Keep its native
            // impact clock and use phase-locked groups of pulses to sustain
            // the resonator between strikes.
            const float rhythm = sine(rotor);
            const float strike = std::clamp(excitation, -3.f, 3.f);
            const float train = osc[0].warped(interpolate, contact);
            const float energy = .61f + .22f * rhythm + .21f * std::abs(strike);
            periodic = train;
            // Cicada ribs snap and recoil. A short return pulse keeps the
            // low harmonics of the motor from eclipsing the played pitch.
            float snap = strike;
            if (mechanism == Tymbal)
            {
                snap = .77f * (strike - .93f * rib);
                rib = strike;
            }
            excitation = .35f * snap + train * energy;
            osc[0].advance(1);
        }
    }
    else
    {
        float carrier = singing ? osc[0].warped(interpolate, contact) : osc[0].render(interpolate);
        float companion =
            paired ? (singing ? osc[1].warped(interpolate, contact * .74f) : osc[1].render(interpolate))
                   : 0.f;
        // A shared pressure field entrains close folds. More widely separated
        // sources produce combination tones without forcing a common F0.
        float couple = paired ? amount * sine(osc[1].phase - osc[0].phase) : 0;
        float burst = sine(shakePhase);
        float pulsing = sub.get();
        flutterAM = 1 + pulsing * (.72f * burst + .28f * throb);
        float jitter = ripple.get() * (.045f * burst + .143f * throb);
        jitter += .066f * shock * noise;
        if (loaded)
            jitter += loadMix * .093f * returnFlow;
        if (singing)
        {
            // Leaky phase error in cycles. The acoustic return can pull a
            // cycle temporarily but cannot drag the singer persistently
            // sharp, flat or into synchrony with the second fold.
            const float step = osc[0].frequency.value;
            const float error =
                std::clamp((couple * .064f + jitter) * freedom - .82f * perturbation, -.041f, .041f);
            jitter = std::clamp(error, (-.042f - perturbation) / step, (.042f - perturbation) / step);
            perturbation += step * jitter;
            couple = 0;
        }
        if (osc[0].advance(1 + couple * .064f + jitter))
        {
            // A bounded, irregular cycle-to-cycle perturbation of effort.
            chaos = 3.91f * chaos * (1 - chaos);
            throb = 2 * chaos - 1;
            flutterAM *= 1 + shock * throb;
        }
        osc[1].advance(1 - couple * .064f - .81f * jitter);
        shakePhase = wrap(shakePhase + step.get());
        excitation = lerp(carrier, companion, ratio);
        periodic = carrier;
        cross = ratio * (1 - ratio);
        excitation += amount * cross * carrier * companion * .82f;
        if (mechanism == Wing)
            excitation *= 1 + .58f * sine(osc[0].phase * 2);
    }

    // Turbulence and radiation use different frequency regions. A little
    // pressure-dependent noise follows the opening of the primary source.
    float tilt = noiseTilt.get();
    noise1 += tilt * (noise - noise1);
    noise2 += tilt * .22f * (noise1 - noise2);
    float turbulence = (noise1 - noise2) * (1.66f + .52f * std::min(2.f, std::abs(excitation)));
    if (impacts)
        turbulence = (noise - noise1) * std::min(1.f, std::abs(excitation));
    const float breath = wind.get();
    const float gain = level.get();
    float value =
        gain * (excitation * flutterAM + breath * turbulence * (1 + breathMod * throb) + .33f * injection);
    if (loaded)
    {
        float response = sac.run(value);
        returnFlow = response / (.23f + std::abs(response));
        value += loadMix * (.78f * response - .21f * value * returnFlow);
    }
    float x = tract(value);
    float p = modes[0].run(x), q = modes[1].run(x), r = modes[2].run(x);
    float main = direct.get() * x + p + q + r;
    if (singing)
    {
        const float branch = voiceBox.propagate(value);
        const float bodyTone = chest.run(gain * periodic);
        main = .78f * main + branch + bodyTone;
        if constexpr (fieldOn)
        {
            if (imprint.enabled())
                main = imprint.sing(main, oldPhase, noise);
            if (pitchFocus.enabled())
            {
                const float change = osc[0].phase - oldPhase;
                main = pitchFocus.process(main, change < 0 ? change + 1.f : change);
            }
        }
    }
    float spread =
        width.get() * (.105f * (r - q) + .09f * gain * breath * (noise1 - noise2) - cross * .16f * p);
    feed = value;
    if (organ.active())
    {
        float physical = organ.process(noise, breath, injection);
        float mix = organ.amount();
        feed += .58f * mix * (gain * physical - feed);
        main = (1 - mix) * main + mix * gain * physical;
        spread *= 1 - mix;
    }
    // Remove slowly changing offsets before the shared insert effects.
    body += highPass * (main - body);
    radiated += highPass * (spread - radiated);
    main -= body;
    spread -= radiated;
    auto compress = [](float v)
    {
        const float peak = std::abs(v);
        if (peak <= .75f)
            return v;
        float extra = peak - .75f;
        return std::copysign(.75f + extra / (1.f + 1.38f * extra), v);
    };
    previousL = lerp(compress(main + spread), releaseL, fade);
    previousR = lerp(compress(main - spread), releaseR, fade);
    fade = std::max(0.f, fade - fadeStep);
    interpolate = std::min(1.f, interpolate + 1.f / block);
    return {previousL, previousR};
}
} // namespace helio::fauna
