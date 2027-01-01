#include "Fauna.h"
#include "Articulation.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace helio::fauna
{
namespace
{
constexpr float twoPi = 2 * std::numbers::pi_v<float>;
float limit(float v) noexcept
{
    return std::clamp(v, 0.f, 1.f);
}
float smooth(float v) noexcept
{
    float x = limit(v);
    return x * x * (3.f - 2.f * x);
}
float mix(float a, float b, float w) noexcept
{
    return a + w * (b - a);
}
float wrap01(float x) noexcept
{
    return x - std::floor(x);
}

struct Posture
{
    float gape, effort, wind;
};
struct Anatomy
{
    Posture points[3];
    float interval, amount, strength;
    Posture at(float x) const noexcept
    {
        // Exact central anchor. Neighbouring postures share a tangent.
        auto curve = [x](float a, float b, float c)
        { return b + (.5f * x) * ((c - a) + x * (a - 2.f * b + c)); };
        const auto& a = points[0];
        const auto& b = points[1];
        const auto& c = points[2];
        return {curve(a.gape, b.gape, c.gape), curve(a.effort, b.effort, c.effort),
                curve(a.wind, b.wind, c.wind)};
    }
};
constexpr Anatomy profiles[] = {
#include "../sound/Singers.inc"
};
static_assert(std::size(profiles) == count && std::size(phrasingTable) == count);

#ifndef HELIO_STUDY_UNTRIMMED
constexpr float vocalGains[][55] = {
#include "../sound/VocalGain.inc"
};
static_assert(std::size(vocalGains) == count);
#endif

float octaveDistance(float frequency, float home) noexcept
{
    return std::clamp(std::log2(std::max(.01f, frequency) / home), -5.f, 5.f);
}
} // namespace

float Singer::random() noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return static_cast<std::int32_t>(state) * (1.f / 2147483648.f);
}

SongFrame Singer::move(const Controls& s, const Call& c, Gesture& g, float hz, float dt, float strength,
                       std::uint32_t seed, bool releasing, bool initial) noexcept
{
    const Song& p = s.song;
    const auto& a = profiles[std::clamp(s.species, 0, count - 1)];
    const auto& b = profiles[std::clamp(s.borrow, 0, count - 1)];
    const auto& form = phrasingTable[std::clamp(s.species, 0, count - 1)];
    if (initial)
    {
        *this = Singer{};
        state = (seed ^ (std::uint32_t(s.species + 1) * 0x63d83595u)) | 1u;
        key = p.key;
        previousHz = hz;
        airPhase = .09f + .085f * random();
        vibratoPhase = .5f + .47f * random();
        timbre = random() * s.variation;
        velocity = strength;
        breath = s.pressure;
        contact = p.closure;
        roll = .5f + .48f * random();
        embouchure = p.posture;
    }
    // Only changes of the playing key excite the transition oscillator.
    // MIDI pitch bend, tuning automation and vibrato pass through directly.
    const bool moved = key != p.key && !initial;
    if (moved)
    {
        key = p.key;
        age = 0;
        float interval = octaveDistance(previousHz, std::max(.01f, hz));
        if (p.slur > .0001f && !p.portamento)
        {
            spring = std::clamp(spring + 1200.f * interval, -6000.f, 6000.f);
            settling = std::max(.006f, p.slur);
        }
        else
            momentum = spring = settling = 0;
        touch = std::min(1.f, std::abs(interval) * 1.83f + .27f);
        // Re-form the mouth on each consonant without restarting airflow.
        timbre = .46f * timbre + .54f * s.variation * random();
    }
    previousHz = hz;
    if (p.portamento || p.slur <= .0001f)
        momentum = spring = settling = 0;
    if (settling > 0)
    {
        // Exact homogeneous response of a mildly underdamped second order
        // tension controller. A second key can arrive in the middle of a turn.
        const float lambda = 5.15f / settling, omega = 3.51f / settling;
        const float d = std::exp(-lambda * dt), c0 = std::cos(omega * dt);
        const float h = std::sin(omega * dt) / omega;
        const float x = spring, v = momentum;
        spring = d * ((c0 + lambda * h) * x + h * v);
        momentum = d * ((c0 - lambda * h) * v - h * (lambda * lambda + omega * omega) * x);
        spring = std::clamp(spring, -6000.f, 6000.f);
        momentum = std::clamp(momentum, -640000.f, 640000.f);
        if (std::abs(spring) + std::abs(momentum) * settling < .001f)
            settling = spring = momentum = 0;
    }
    elapsed = std::min(elapsed + dt, 64.f);
    age = std::min(age + dt, 2.f);
    touch *= std::max(0.f, 1 - 17.f * dt);
    const float onTime = std::max(.003f, p.onset * (1 - .31f * (strength - .65f)));
    if (!releasing)
    {
        onset = limit(onset + dt / onTime);
        releasePhase = std::max(0.f, releasePhase - 55 * dt);
    }
    else
    {
        if (!released)
            tailPitch = spring;
        releasePhase = limit(releasePhase + dt / std::max(.01f, p.end));
    }
    released = releasing;
    const float attack = smooth(onset);
    const float fade = smooth(releasePhase);
    const float envelope = attack * (1.f - fade);
    const float onsetAir = 4.f * attack * (1.f - attack);
    const float exitAir = 4.f * fade * (1.f - fade);
    const float slur = touch * smooth(age * 108.f);
    auto follow = [&](float& x, float y, float speed)
    {
        x += (y - x) * std::min(1.f, dt * speed);
        return x;
    };
    // Innovations with constant stationary variance at any sample rate.
    // A separate random stream keeps the breathing clock independent of the
    // number of generated audio samples and the excitation mechanism.
    auto relax = [&](float& x, float speed)
    {
        float k = std::min(.98f, dt * speed);
        x += std::sqrt(k * (2.f - k)) * random() - k * x;
        return x;
    };
    relax(lung, 3.3f);
    relax(lip, 19.f);
    relax(muscle, 8.4f);
    relax(shake, 111.f);
    relax(rate, 4.6f);
    relax(rough, 455.f);
    follow(slow, muscle, 11.f);
    follow(mean, slow, 1.65f);
    follow(velocity, strength, initial ? 4000.f : 59.f);
    follow(breath, s.pressure, 114.f);
    const float animalRate = std::clamp(c.shake * .049f, .06f, .92f);
    const float speed = 1 + .13f * lung + .084f * timbre;
    airPhase = wrap01(airPhase + dt * std::clamp(speed, .54f, 1.57f) / std::max(.3f, p.period));
    // Two unequal halves of a breath. There is no gap, table wrap or
    // compulsory inhalation when a singer is held indefinitely.
    const float phase = twoPi * airPhase;
    float support = std::sin(phase) + .24f * std::sin(2 * phase + .33f);
    follow(fill, support + .31f * lung, 10.f);
    // Articulation lives on its own clock, isolated from the note target.
    // A new attack may start in a rolled or constricted register. Connected
    // notes get a small re-articulation and keep the same pressure reservoir.
    float openTime = std::max(.014f, form.transition * (.69f + 4.2f * p.onset) *
                                         (1 + .12f * timbre - .16f * (velocity - .72f)));
    const float start = 1 - smooth(elapsed / openTime);
    float consonant = p.accent * std::max(start, .56f * slur);
    const float articulating = consonant + p.accent * .71f * fade;
    roll = wrap01(roll + dt * form.tremor * (1 + .06f * lung + .024f * lip + .07f * timbre));
    const float rollCycle = std::sin(twoPi * roll);
    const float catchStrength = form.flutter * consonant;
    float rattle = catchStrength * (rollCycle + .23f * std::sin(2 * twoPi * roll - .31f));
    // Limited tongue and throat motion winds around the chosen vowel.
    follow(pull, lip + .36f * rate, 22.f);
    follow(movement, .57f * fill + .54f * pull + .32f * slow, 12.f);
    float dynamic = p.breath * (.29f * fill + .045f * lip + .106f * movement);
    dynamic += .25f * rattle - .18f * catchStrength;
    float drive = std::clamp(breath * (1 + dynamic) * (1 - .17f * slur), 0.f, 1.8f);
    float force = limit(.59f * (drive - .1f) + .18f * (velocity - .54f));
    float effort = (force - .53f) + .105f * timbre;
    // Vibrato belongs to the sustained phrase. Slurred notes keep the
    // oscillator phase but relax the vibrato a little as the fold retunes.
    float rateScale = 1 + .027f * timbre + .061f * rate + .034f * fill + .018f * effort;
    rateScale += p.accent * (.145f * (animalRate - .4f) + .053f * movement);
    vibratoPhase = wrap01(vibratoPhase + dt * p.speed * std::clamp(rateScale, .68f, 1.32f));
    const float v = twoPi * vibratoPhase;
    float vibratoShape = std::sin(v) + (.036f + .071f * animalRate) * std::sin(2 * v - .56f);
    float ramp = smooth((elapsed - p.delay) / (.128f + .48f * p.delay));
    follow(vibratoLevel,
           ramp * p.vibrato * std::clamp(1 + .21f * lung + .31f * effort + .24f * movement, .22f, 1.76f) *
               (1 - .7f * touch),
           21.f);
    float vibrato = vibratoShape * vibratoLevel;
    const float wander = p.drift * std::clamp(1.79f * (slow - mean) + .41f * lip, -2.7f, 2.7f);
    const float texture = p.flutter * (.26f + .74f * limit(1.23f * c.jitter));
    float fluctuation = texture * (6.f * shake + 7.f * rough + 11.f * (drive - breath));
    float approach =
        p.scoop * (1 - smooth(elapsed / (.026f + 1.13f * onTime + .28f * form.transition * p.accent)));
    fluctuation += p.flutter * rattle * 37.f;
    float departure = p.drop * smooth(releasePhase * .92f);
    float bend = releasing ? mix(spring, tailPitch, fade) : spring;
    float cents = std::clamp(approach + bend + departure + vibrato + wander + fluctuation, -7200.f, 7200.f);
    float octaves = octaveDistance(hz, c.home) + (p.fine + cents) / 1200.f;
    const float registerShift = std::clamp(octaves, -1.f, 1.f);
    // Independent labial tension and contact, even with fixed F0. The
    // servo changes effective length while closure changes the duty cycle.
    float modulation = p.breath * (.19f * fill + .34f * movement + .06f * lip) + .08f * timbre;
    modulation -= .24f * articulating;
    float direction = std::clamp(p.posture + modulation + effort * .38f - .41f * (1 - envelope) +
                                     .16f * slur + .07f * registerShift,
                                 -1.f, 1.f);
    float x = follow(embouchure, direction, 31.f);
    float closure = follow(
        contact,
        std::clamp(p.closure + .17f * effort - .20f * (1 - attack) - .21f * fade + .035f * lip * p.breath,
                   -1.f, 1.f),
        69.f);
    auto pose = a.at(x);
    if (s.cross > 0)
    {
        auto donor = b.at(x);
        pose.gape = mix(pose.gape, donor.gape, s.cross);
        pose.effort = mix(pose.effort, donor.effort, s.cross);
        pose.wind = mix(pose.wind, donor.wind, s.cross);
    }
    // There is no time lookup into the original pitch contour. A donor
    // contributes its articulation but cannot take the musical note away.
    g.pitch = .01f * (p.fine + cents);
    g.other = g.pitch + a.interval + p.flutter * (.08f * shake + .07f * rate);
    g.balance = a.amount * std::clamp(.65f + .17f * fill * p.breath + .18f * x, .3f, .95f);
    float opening = std::max(.15f, 1.f - form.lift * consonant);
    g.level = (.48f + .51f * a.strength) * envelope *
              std::max(.16f, 1 + dynamic * .52f - .14f * slur + .34f * rattle - .09f * catchStrength) *
              opening;
    g.gape = limit(pose.gape + s.aperture + .011f * p.breath * lip + .041f * rattle -
                   form.jaw * articulating + .064f * movement * p.breath);
    g.edge = pose.effort + .42f * p.tension + .24f * closure + .071f * registerShift + .042f * timbre +
             .07f * slur + .024f * vibratoShape * ramp * limit(p.vibrato / 51.f);
    g.edge += form.colour * articulating + .15f * rattle + .118f * movement * p.breath;
    g.wind = pose.wind + form.hiss * (consonant + .47f * p.accent * exitAir) +
             (.073f + .10f * c.noise) * (onsetAir + .63f * exitAir + .31f * slur) +
             .23f * std::max(0.f, -closure);
    float followAmount = c.primary == Syrinx && c.home > 1200.f ? .93f
                         : c.primary == Syrinx                  ? .42f
                         : c.primary == Pulse                   ? .09f
                                                                : .13f;
    // Only the flexible oral band follows pitch. The longer tube and upper
    // resonances stay with the animal. Low mammal voices keep nearly all
    // formants in place, high whistles can move a much larger distance.
    float tuning = std::clamp(octaves, -2.5f, 2.5f) * p.track * followAmount;
    SongFrame out;
    out.drive = drive;
    out.side = form.side * (1 + .14f * x + .11f * articulating);
    out.passage = std::clamp(form.passage * (1.39f - .86f * g.gape + .53f * consonant), .016f, 2.4f);
    out.radiation = form.body;
#ifndef HELIO_STUDY_UNTRIMMED
    // Use the played note and the continuous key transition only. Vibrato
    // and formant changes should not turn into a control-rate gain pump.
    const auto& curve = vocalGains[std::clamp(s.species, 0, count - 1)];
    float midi = 69.f + 12.f * std::log2(std::max(1.f, hz) / 440.f) + .01f * (p.fine + bend);
    float idx = std::clamp(.5f * (midi - 16.f), 0.f, 54.f);
    int low = std::min(53, int(idx));
    float weight = mix(curve[low], curve[low + 1], idx - low);
    if (initial)
        levelScale = weight;
    out.gain = follow(levelScale, weight, 73.f);
#endif
    out.closure = closure;
    out.effort = effort;
    out.aperture = g.gape;
    out.throat = x;
    out.tract = std::exp2(tuning);
    out.variation = cents * .01f;
    out.tune = p.fine * .01f;
    out.flutter = texture;
    out.vibrato = vibrato;
    out.breath = fill;
    out.attack = attack;
    out.release = fade;
    return out;
}
} // namespace helio::fauna
