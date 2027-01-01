#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace helio::tract
{
constexpr int cells = 32, nose = 22, port = 14;
// Signed recruitment of opposing muscle groups, quantised in the score.
// A negative Jaw command raises the mandible. Positive Glottis abducts
// the folds, negative Glottis tightens them. Breath drives lung pressure.
enum Muscle
{
    Jaw,
    Root,
    Dorsum,
    Tip,
    Protrude,
    Round,
    Lips,
    Teeth,
    Velum,
    Glottis,
    Breath,
    Groove,
    Lateral,
    Laxity,
    Pharynx,
    muscles
};
struct Motor
{
    using Force = std::array<std::int8_t, muscles>;
    Force from{}, to{};
    std::uint8_t start = 0, finish = 100; // recruitment transition, percent of event duration
    float drive(Muscle muscle, float progress) const noexcept;
};

inline constexpr Motor restDrive()
{
    Motor m;
    m.from[Breath] = m.to[Breath] = 80;
    return m;
}
// The audio engine receives only durations and actuator commands. An empty
// sequence leaves the anatomy under direct player control for the whole note.
struct Cue
{
    float duration = 0, force = 1, bend = 0, mobility = 1;
};
struct Sequence
{
    static constexpr int max = 128;
    std::array<Cue, max> cue{};
    std::array<Motor, max> motor{};
    int size = 0, hold = -1;
    unsigned revision = 0;
};
struct Anatomy
{
    float tongue = .5f, throat = .5f, jaw = .5f, nasal = 0, length = 1;
    float valveArea = .077f; // effective glottal area in cm² on the shared mouth scale
    float pressure = 1, grit = .5f, diction = 1, beak = 0;
    float teeth = .55f, sac = 0, membrane = 0;
};
struct Pose
{
    std::array<float, cells> area{};            // cm²
    float length = 17.5f, nasal = 0, voice = 1; // cm, fraction, fraction
    float pressure = 0, flow = 0;               // available glottal pressure (kPa), total flow (L/s)
    float place = .8f, strength = 0, jaw = .5f, tongue = .5f, lips = .5f;
    float dentalGap = 0, sacInflation = 0, membraneMotion = 0; // normalised
};
class Mouth
{
    struct Fibre
    {
        float recruited = 0, x = 0, v = 0;
        void move(float signal, float force, float omega, float damping, float dt) noexcept;
    };
    // Two independent shunt loads on the waveguide. A plug of air on a
    // compliant sac and a membrane on a rim both exchange energy with it.
    struct Branch
    {
        float x = 0, v = 0, q = 0, coupling = 0, loss = 0, l = 0, r = 0;
        void tune(float leftArea, float rightArea, float step, float hz, float aperture, float drag) noexcept;
        float scatter(float& upstream, float& downstream, float contact = 0) noexcept;
    };
    Branch sac, membrane;
    static constexpr int sacPort = 8, membranePort = 6;
    std::array<Fibre, muscles> fibre{};
    std::array<float, muscles> load{};
    std::array<float, cells> right{}, left{}, reflect{}, transmit{};
    std::array<float, cells> nextReflect{}, nextTransmit{};
    std::array<float, nose> forward{}, backward{};
    std::array<float, 3> junction{}, nextJunction{};
    Pose pose{};
    float chamber = 0, prev = 0, mouth = 0, output = 0, dc = 0, phase = 0, prior = 0;
    float jet = 0, dentalJet = 0, breath = 0, filter = 0, eddy = 0, wind = 0, voiced = 0;
    float toothWake = 0;
    float expansion = 0, flutter = 0, stepTime = 17.5f / (35000.f * cells);
    int obstacle = 0;
    unsigned random = 1, toothRandom = 71;
    bool fresh = true;
    void deform(const Anatomy&) noexcept;
    void airflow(const Anatomy&, float dt) noexcept;
    float propagate(float excitation) noexcept;

  public:
    // advance runs on the control clock, process on the host sample clock.
    const Pose& advance(const Motor&, float progress, const Anatomy&, float dt) noexcept;
    float process(float feed, float inv) noexcept;
};
} // namespace helio::tract
