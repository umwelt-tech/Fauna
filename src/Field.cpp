#include "Fauna.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace helio::fauna
{
namespace
{
constexpr int H = Spectrum::partials;
constexpr int B = Spectrum::bands;
constexpr int K = Spectrum::frames;
alignas(64) constexpr std::uint16_t field[][K][2 * H + B + 2] = {
#include "../sound/Field.inc"
};
static_assert(std::size(field) == human);
constexpr float tau = 2.f * std::numbers::pi_v<float>;
constexpr float bandHz[B] = {125, 250, 500, 1000, 2000, 4000, 8000, 12000};
// Rates are deliberately in Hz, independently of the played key. Depth,
// pulse and articulation are performance choices. A zero rate is a quiet,
// continuous breath with no periodic re-articulation.
struct Rhythm
{
    float hz, depth, pressure;
};
constexpr Rhythm movement[] = {{0, 0, 0},
                               {0, 0, 0},
                               {5.3f, .09f, .028f},
                               {0, 0, 0},
                               {18, .175f, .068f},
                               {0, 0, 0},
                               {28.4f, .55f, .335f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {1.83f, .28f, .69f},
                               {0, 0, 0},
                               {6.3f, .16f, .067f},
                               {4.31f, .07f, .052f},
                               {4.62f, .105f, .16f},
                               {20.7f, .35f, .79f},
                               {23.4f, .119f, .17f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {0, 0, 0},
                               {10.1f, .341f, .37f},
                               {0, 0, 0},
                               {7.5f, .192f, .153f},
                               {34.6f, .189f, .26f},
                               {23.3f, .117f, .23f},
                               {4.8f, .159f, .072f},
                               {7.12f, .17f, .067f},
                               {6.83f, .18f, .177f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {0, 0, 0},
                               {0, 0, 0},
                               {0, 0, 0},
                               {3.82f, .33f, .314f},
                               {3.03f, .251f, .31f},
                               {13.3f, .145f, .227f},
                               {27.4f, .282f, .28f},
                               {17.5f, .528f, .31f},
                               {84.2f, .295f, .669f},
                               {48, .24f, .89f},
                               {6.7f, .086f, .104f}};
static_assert(std::size(movement) == human);

float clamp01(float x) noexcept
{
    return std::clamp(x, 0.f, 1.f);
}
float ease(float v) noexcept
{
    float x = clamp01(v);
    return x * x * (3.f - 2.f * x);
}
float wrap(float x) noexcept
{
    return x - std::floor(x);
}
float mix(float a, float b, float x) noexcept
{
    return a + x * (b - a);
}
float randomPhase(std::uint32_t seed, unsigned mult) noexcept
{
    return float(((seed ^ 0xcab73251u) * mult) >> 9) * (1.f / 8388608.f);
}

// Interpolate in frequency after removing the average source roll-off. The
// measured line spectrum samples the combined output of source and tract.
// The split between them is approximate, especially on high whistles.
float response(const std::array<float, H>& curve, float index) noexcept
{
    float x = std::clamp(index, 0.f, float(H));
    int i = std::min(int(x), H - 1);
    float a = curve[i];
    float b = i + 1 < H ? curve[i + 1] : 0.f;
    return mix(a, b, x - i);
}
} // namespace

const void* fieldData() noexcept
{
    return field;
}
std::size_t fieldBytes() noexcept
{
    return sizeof(field);
}
float cadence(int species) noexcept
{
    return movement[std::clamp(species, 0, human - 1)].hz;
}

Spectrum measurement(int species, float position) noexcept
{
    Spectrum s;
    const auto& table = field[std::clamp(species, 0, human - 1)];
    const float x = clamp01(position) * (K - 1);
    int n = std::min(K - 2, int(x));
    auto at = [&](int j) { return mix(float(table[n][j]), float(table[n + 1][j]), x - n); };
    s.reference = .25f * at(0);
    s.level = (2.f / 65535.f) * at(1);
    for (int j = 0; j < H; j++)
        s.harmonics[j] = at(2 + j) * (1.f / 65535.f);
    for (int j = 0; j < B; j++)
        s.turbulence[j] = at(2 + H + j) * (1.f / 65535.f);
    for (int j = 0; j < H; j++)
        s.cloud[j] = at(2 + H + B + j) * (1.f / 65535.f);
    return s;
}

// Two-pole coloured noise at the control rate. A noise innovation with
// unit variance gives the first section unit stationary power. The
// correction for the second section is shared across all the partials.
float FieldVoice::Scatter::move(float decay, float kick, float random) noexcept
{
    first = decay * first + kick * random;
    second += (1.f - decay) * (first - second);
    return second;
}
float FieldVoice::variation() noexcept
{
    auto draw = [this]()
    {
        stream ^= stream << 13;
        stream ^= stream >> 17;
        stream ^= stream << 5;
        return float(std::int32_t(stream)) * (1.f / 2147483648.f);
    };
    const auto x = draw();
    return (x + draw()) * 1.224744871f;
}

void FieldVoice::reset() noexcept
{
    *this = FieldVoice{};
}

void FieldVoice::Filter::set(float f) noexcept
{
    // Damped bandpass driven by a first difference at a two-sample lag.
    // The squared norm of (1-z^-2)/(1-a z^-1 + r^2 z^-2) is 2/(1-r^2).
    // A uniform input in [-1,1] has variance 1/3.
    const float fc = std::min(.432f, f);
    const float radius = std::exp(-2.09f * fc);
    a = 2 * radius * std::cos(tau * fc);
    b = -radius * radius;
    scale = std::sqrt(1.5f * (1 + b)) * ease((.494f - f) * 19);
    w = z = gain = slope = 0;
}
float FieldVoice::Filter::tick(float x) noexcept
{
    float y = a * z + b * w + x;
    w = z;
    z = y;
    const float v = y * gain;
    gain += slope;
    return v;
}

float FieldVoice::bend(const Controls& s, const SongFrame& phrase, float dt, bool released,
                       bool initial) noexcept
{
    // A one-way entrance into the chosen vowel. Hold it indefinitely,
    // independent of the animal's own pitch. On lift, leave from the
    // current mouth position, including a lift before the vowel.
    const auto& f = s.song.field;
    float amount = clamp01(f.inflection) * std::min(1.f, 2.f * f.mix);
    float semitones = 0;
    if (amount > 0 && (age < 1 || released))
    {
        auto hz = [&](float location)
        {
            const auto& table = field[std::clamp(s.species, 0, helio::fauna::human - 1)];
            float u = clamp01(location) * (K - 1);
            int i = std::min(K - 2, int(u));
            return mix(float(table[i][0]), float(table[i + 1][0]), u - i);
        };
        float at = f.position * (active || initial ? ease(age) : 1.f);
        float origin = f.position;
        if (released)
        {
            if (!ending)
                departure = delta;
            origin = ending ? exit : place;
            at = mix(origin, 1.f, phrase.release);
        }
        const float raw = 12 * std::log2(hz(at) / hz(origin));
        semitones = amount * std::clamp(raw, -7.5f, 7.5f);
        if (released)
            semitones += departure * (1 - phrase.release);
    }
    if (initial)
        delta = semitones;
    delta += std::min(1.f, dt * 162.f) * (semitones - delta);
    if (std::abs(delta) < 1.e-6f)
        delta = 0;
    return delta;
}

void FieldVoice::move(const Controls& s, const Gesture& g, const SongFrame& phrase, float inv, float step,
                      float valve, float force, float air, float effort, float texture, std::uint32_t seed,
                      bool released, bool initial) noexcept
{
    const auto& f = s.song.field;
    float wanted = clamp01(f.mix);
    if (wanted == 0 && blend < .0001f)
    {
        if (active)
            reset();
        return;
    }
    constexpr float samples = 16.f;
    constexpr float perSample = 1.f / samples;
    const float dt = samples * inv;
    const int species = std::clamp(s.species, 0, helio::fauna::human - 1);
    const auto& rhythm = movement[species];
    const bool fresh = !active;
    const float seconds = std::clamp(f.time, .02f, 2.f);
    const float motion = clamp01(f.motion);
    const float grain = std::clamp(f.grain, 0.f, 1.65f);
    if (fresh)
    {
        active = true;
        stream = (seed + std::uint32_t(species) * 90392729u + 0xcb359a03u) | 1u;
        beat = .067f * randomPhase(seed, 2712958711u);
        fast = randomPhase(seed, 15485863u);
        turn = randomPhase(seed, 1181783497u);
        flutter = randomPhase(seed, 1664525u);
        note = s.song.key;
        age = initial ? 0 : 1;
        place = initial ? (1 - motion) * f.position : f.position;
        if (initial)
            blend = wanted;
        for (int i = 0; i < B; i++)
            filters[i].set(bandHz[i] * inv);
    }
    const float moving = std::min(1.f, dt * 160.f);
    increment = (wanted - blend) * moving * perSample;
    if (note != s.song.key)
    {
        direction = note < s.song.key ? -1.f : .74f;
        note = s.song.key;
        slide = 1;
    }
    slide *= std::max(0.f, 1 - dt * 15.f);
    if (released && !ending)
        exit = place;
    ending = released;
    age = clamp01(age + dt / seconds);

    // Motion independent of the pitch clock. The singer supplies its own
    // correlated breath and irregular muscular motion. Neither the field
    // note's F0 trajectory nor the timing of a recorded phrase is replayed.
    const float pace = std::clamp(f.pace, 0.f, 3.f);
    fast = wrap(fast + dt * pace * (1.29f + .26f * phrase.breath));
    turn = wrap(turn + dt * pace * (.42f + .045f * texture));
    flutter = wrap(flutter + dt * pace * (6.12f + .36f * texture));
    float sway = std::sin(tau * turn) + .29f * std::sin(tau * fast) + .23f * phrase.breath;
    float rate = rhythm.hz * pace * std::clamp(1.f + .043f * sway + .039f * texture, .56f, 1.46f);
    beat = wrap(beat + dt * rate);
    const float pulse = std::sin(tau * beat);
    const float cycle =
        std::clamp((.17f * std::sin(tau * flutter) + .43f * texture) * s.song.flutter, -.41f, .41f);
    float path =
        f.position + motion * (.042f * sway + .137f * direction * slide - .035f * pulse * rhythm.pressure +
                               .12f * s.aperture + .077f * s.song.posture + .037f * (force - .5f));
    path = mix(path * ease(age), path, 1 - motion);
    if (ending)
        path = mix(exit, 1.f, motion * phrase.release);
    place += (clamp01(path) - place) * std::min(1.f, dt * 116.f);
    const Spectrum frame = measurement(species, place);
    // Keep the resonances attached to the instrument, to a degree chosen
    // by the musician. The exact harmonic pattern survives in the other
    // branch, even far from the register of the observed gesture.
    const float hz = step / inv;
    const float oral =
        std::clamp(.63f * s.aperture + .39f * s.song.posture + .18f * (phrase.throat - .5f) + .052f * cycle,
                   -.85f, .85f);
    const float shift = std::clamp(s.size / 12.f - .64f * oral, -2.f, 2.f);
    const float location = std::clamp(hz / std::max(1.f, frame.reference), .002f, 12.f);
    const float ratio = std::clamp(location * std::exp2(shift), .002f, 5.75f);
    const float fixed = clamp01(f.formants);
    const float tilt = std::clamp(s.colour * .49f + .39f * s.song.tension + .36f * phrase.closure +
                                      .23f * (force - .46f) + .14f * (effort - .52f) + .11f * cycle,
                                  -.81f, .78f);
    const float brightness = std::exp2(tilt);
    float shading = 1;
    const float colour = std::exp2(tilt * .124f);
    const float effortScale = std::clamp(1 + grain * (rhythm.depth * pulse + .08f * cycle), .19f, 1.92f);
    const float dynamic = mix(1.f, frame.level, motion * .83f);
    const float source = g.level * std::clamp(valve, 0.f, 1.f) * (.46f + force) * dynamic * effortScale;
    const float out = .193f * source;
    const float high = ease((.456f - step) * 13.f);
    // Compensate the descending harmonic roll-off when the frequency
    // sampling grid gets denser. The first partial always follows the key.
    const float secondary = std::sqrt(ratio);
    const float contour = std::min(1.f, 1.35f * step);
    const float focus = clamp01(s.song.focus);
    const float width = std::clamp(f.spread * s.rough, 0.f, 1.86f);
    // Diffuse partials with two independent innovations in quadrature.
    // Dampen above Nyquist and cap at a fraction of the played pitch for
    // low-register clarity. A separate diffuser follows every partial.
    const float band = std::clamp(.22f * hz, 5.f, 235.f);
    const float fade = std::exp(-tau * dt * band * (.73f + .47f * width));
    const float kick = std::sqrt(1 - fade * fade);
    const float restore = (1 + fade) / std::sqrt(1 + fade * fade);
    Notes levels{}, diffuse{};
    float energy = 0;
    int highest = 1;
    for (int j = 0; j < H; j++)
    {
        const float num = float(j + 1);
        const float edge = ease((.449f - num * step) * 11.f);
        if (edge == 0)
            break;
        const float index = num * ratio - 1.f;
        float movingLevel = frame.harmonics[j];
        // Anchor resolved upper harmonics only. A single strong whistle
        // must not turn into a saw wave when it is played well below the
        // reference register.
        const float knee = std::max(num - 8.f, 0.f) * std::max(0.f, 1 - ratio);
        const float density = 1.f / (1.f + .009f * knee * knee);
        float fixedLevel = j == 0 ? movingLevel
                                  : response(frame.harmonics, std::max(1.f, index)) * secondary * density *
                                        ease(.72f * (index + .4f));
        const float weight = fixed * .86f;
        float mist = mix(frame.cloud[j], response(frame.cloud, index), j == 0 ? 0.f : weight);
        float diffusePart = std::min(.983f, mist * width * width * 1.59f);
        if (j == 0)
            diffusePart *= .083f * std::min(1.f, 1.7f * s.song.flutter) * (1 - .94f * focus);
        else
            diffusePart *= 1 - .31f * focus;
        diffuse[j] = diffusePart;
        // Raised spectral floor only on the first partial. Retain pitch
        // through crossings of a resonant peak by neighbouring harmonics.
        float amp = mix(movingLevel, fixedLevel, weight);
        if (j == 0)
            amp = std::max(amp, movingLevel * .70f + .123f + .178f * focus);
        if (j > 0)
        {
            shading *= colour;
            amp *= std::clamp(brightness * shading, .16f, 4.4f);
        }
        amp *= edge;
        levels[j] = amp;
        energy += amp * amp;
        if (amp > 1.e-5f)
            highest = j + 1;
    }
    const float normal = out * high / std::sqrt(std::max(.012f, energy));
    count = std::max(target, highest);
    for (int j = 0; j < count; j++)
    {
        // Fixed Rudin–Shapiro signs spread a broad source pulse in time.
        // No phases from the recordings are stored in the model.
        unsigned k = unsigned(j), adjacent = k & (k >> 1);
        adjacent ^= adjacent >> 2;
        adjacent ^= adjacent >> 1;
        float a = normal * levels[j] * ((adjacent & 1u) ? -1.f : 1.f);
        const float real = radial[j].move(fade, kick, variation());
        const float imag = transverse[j].move(fade, kick, variation());
        const float noisy = restore * std::sqrt(.5f * diffuse[j]);
        const float ca = a * (std::sqrt(1 - diffuse[j]) + noisy * real);
        const float cb = a * noisy * imag;
        if (fresh)
        {
            old[j] = ca;
            side[j] = cb;
        }
        change[j] = (ca - old[j]) * perSample;
        rotate[j] = (cb - side[j]) * perSample;
    }
    target = highest;
    const float opening = std::clamp(air * (1.f + .42f * rhythm.pressure * pulse), 0.f, 2.34f);
    const float noise =
        out * grain * opening * (1 - .76f * focus * focus) * (.62f + .7f * (1.f - force) + .19f * contour);
    for (int j = 0; j < B; j++)
    {
        auto& filter = filters[j];
        float a = noise * frame.turbulence[j] * filter.scale;
        if (fresh)
            filter.gain = a;
        filter.slope = (a - filter.gain) * perSample;
    }
}

float FieldVoice::sing(float original, float phase, float random) noexcept
{
    const float a = std::sin(tau * phase);
    const float twice = 2 * std::cos(tau * phase);
    float prev = 0, curr = a, sum = 0;
    float before = 1, other = .5f * twice;
    for (int j = 0; j < count; j++)
    {
        sum += old[j] * curr + side[j] * other;
        old[j] += change[j];
        side[j] += rotate[j];
        const float cosine = twice * other - before;
        before = other;
        other = cosine;
        const float next = twice * curr - prev;
        prev = curr;
        curr = next;
    }
    // The excitation and the original voice share a phase and breath but
    // have independent radiation paths. Keep turbulence live at all pitches.
    const float x = random - noiseY;
    noiseY = noiseX;
    noiseX = random;
    for (auto& filter : filters)
        sum += filter.tick(x);
    const float wet = clamp01(blend);
    blend += increment;
    return mix(original, sum, wet) * (1.f + .69f * wet * (1 - wet));
}
} // namespace helio::fauna
