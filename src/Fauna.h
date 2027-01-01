#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace helio {struct Stereo {float l = 0, r = 0;};}
#include "AnimalBody.h"
#include "Singing.h"
#include "VoiceBox.h"
#include "PitchFocus.h"
#include <array>

namespace helio::fauna
{
constexpr int human = 40, count = human + 1, bands = 8, shapes = 65, period = 1024, length = period + 4;
constexpr std::size_t foldBytes = 3 * bands * shapes * length * sizeof(float);
void prepareFolds();
enum Source
{
    Syrinx,
    Fold,
    Pulse,
    Tooth,
    Rasp,
    Tymbal,
    Tick,
    Wing
};
enum Behaviour
{
    Once,
    Cycle,
    Hold,
    Scan
};
struct Gesture
{
    // Frequencies in semitones relative to the species' home pitch.
    float pitch, level, gape, other, balance, edge, wind;
};
struct Call
{
    const char* name;
    const char* family;
    const char* action;
    int first, size, primary, secondary;
    float seconds, home, rest, sustain;
    // Source / tube / radiation. The three resonators include a variable
    // oral cavity, a second peak and a broader colour band.
    float effort, reflection, tube, direct;
    float resonance[3], gain[3], q[3];
    float noise, jitter, shake, depth, output;
    // Intensity-dependent radiation and a lateral cavity. A zero cavity
    // frequency removes the branch completely, including its sample loop.
    float shading, cavity, loading, jump;
};
const Call& animal(int id) noexcept;
Gesture gesture(int id, float position) noexcept;
struct Region
{
    const void* data;
    std::size_t size;
};
std::array<Region, 4> pages() noexcept;

constexpr int handles = 16;
struct Controls
{
    int species = 0, behaviour = Cycle, borrow = 0;
    bool tuned = false;
    float rate = 1, gaps = 1, start = 0, width = .66f;
    float pressure = 1, contour = 1, size = 0, aperture = 0, air = 1, split = 1, tuning = 0;
    float coupling = 0, rough = 1, variation = .55f, cross = 0, scan = .5f, colour = 0;
    // The two lanes are read on the control clock only. No pointer is retained.
    const float* pitch = nullptr;
    const float* strength = nullptr;
    Song song;
    Anatomy anatomy;
};
Gesture design(const Controls& settings, float position) noexcept;
struct Status
{
    float position = 0, hz = 0, other = 0, level = 0, blend = 0, gape = 0, drift = 0;
    int iteration = 0;
    float carrier = 0, donor = 0, contour = 1, interval = 0, twin = 1, pace = 1;
    bool singing = false;
    float vibrato = 0, flow = 0, closure = 0, tension = 0, bend = 0, attack = 0, exit = 0;
    float glottisArea = 0, tissueHz = 0, tissueLength = 0, contactRatio = 0;
    float organHz = 0, organFlow = 0, organPressure = 0, jetHz = 0, extension = 0, chamber = 0;
    float fieldPosition = 0, fieldPulse = 0, fieldMix = 0;
};
class Voice
{
  public:
    void reset() noexcept;
    bool active() const noexcept { return index >= 0; }
    void update(const Controls&, float frequency, float inverseRate, float velocity, uint32_t seed,
                bool release) noexcept;
    Stereo next(float injection = 0.f) noexcept;
    // Excitation upstream of species-specific radiation, for a shared articulating tract.
    float vocalFeed() const noexcept {return feed;}
    Status status() const noexcept { return meter; }

  private:
    // Keep the arithmetic for legacy patches in its own instantiation.
    template <bool field>
    void advance(const Controls&, float frequency, float inverseRate, float velocity, uint32_t seed,
                 bool release) noexcept;
    template <bool field> Stereo sample(float injection) noexcept;
    bool expanded = false;
    static constexpr int block = 16;
    struct Ramp
    {
        float value = 0, step = 0;
        void set(float goal, bool first) noexcept
        {
            if (first)
                value = goal;
            step = (goal - value) * (1.f / block);
        }
        float get() noexcept
        {
            float a = value;
            value += step;
            return a;
        }
    };
    struct Shape
    {
        const float (*a)[length] = nullptr;
        const float (*b)[length] = nullptr;
        float mix = 0, band = 0;
        void set(int source, float force, float hzNorm) noexcept;
        float lookup(float phase) const noexcept;
    };
    struct Osc
    {
        float phase = 0;
        Ramp frequency;
        Shape current, target;
        void set(int source, float effort, float step, bool first, float margin = 1) noexcept;
        float warped(float t, float skew) const noexcept;
        float render(float interpolation) const noexcept;
        bool advance(float detune) noexcept;
    } osc[2];
    struct Mode
    {
        float a = 0, b = 0;
        Ramp frequency, loss, gain;
        void set(float normalised, float q, float volume, bool first) noexcept;
        float run(float drive) noexcept;
    } modes[3], sac;
    static constexpr int ringSize = 1024;
    std::array<float, ringSize> tube{};
    unsigned cursor = 0, written = 0;
    float reflected = 0, previousEffort = 0;
    float regime = 0, returnFlow = 0, loadMix = 0;
    bool loaded = false;
    Ramp delay, reflection, blend, direct, level, wind, width, sub, ripple, link, step, noiseTilt;
    float tract(float pressure) noexcept;
    float impulse(float rnd) noexcept;
    float uniform() noexcept;
    void choose(float amount) noexcept;
    int index = -1, mechanism = 0, iteration = 0;
    uint32_t random = 1;
    double position = 0, silence = 0;
    float factor = 1, speed = 1, levelFactor = 1, angle = 0, shift = 0;
    float rotor = 0, tooth = 0, throb = 0, shakePhase = 0, last = 0;
    float flutter = 0, drive = 0, instability = 0, drift = 0, chaos = .714f;
    float noise1 = 0, noise2 = 0, radiated = 0, body = 0;
    float feed = 0;
    float highPass = 0, fadeStep = 0, breathMod = 0, shock = 0;
    float interpolate = 1, fade = 0, previousL = 0, previousR = 0, releaseL = 0, releaseR = 0;

    Singer singer;
    VoiceBox voiceBox;
    Mode chest;
    Ramp skew;
    float perturbation = 0, freedom = 0, rib = 0;
    bool finished = false, paired = false, singing = false;
    Status meter;
    PitchFocus pitchFocus;
    FieldVoice imprint;
    AnimalBody organ;
};
} // namespace helio::fauna
