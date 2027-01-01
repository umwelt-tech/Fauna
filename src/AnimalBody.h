#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace helio::fauna
{
struct Muscles
{
    float blend = .64f, stretch = .42f, body = .40f, adduction = .46f;
    float abduction = .15f, hyoid = .5f, tongue = .5f, throat = .5f, variation = .28f;
};

// Effective dimensions in mm, kPa and mL. The profile is selected before
// entering the solver. All 41 profiles share its state and equations.
struct Anatomy
{
    float mix = .3f;
    bool bird = false;
    float fold = 16, stress = 45, gap = .15f, pressure = 1.2f, damping = .32f, lock = 1;
    float length = 245, bore = 22, outlet = 19, nose = 310, port = .18f;
    float volume = .75f, beak = 2.3f, wall = .32f, feedback = .75f;
    float twin = 0, interval = 4, motion = .65f;
    float pads = 0, cycle = 0, whistle = 0;
    Muscles muscles{};
    float naturalHz() const noexcept;
};
struct Specimen
{
    const char* name;
    int species;
    Anatomy body;
};
extern const std::array<Specimen, 6> specimens;

// Commands for a single control period. No audio or per-cycle shape data.
struct Recruitment
{
    float hz = 0, drive = 0, voicing = 0, contact = 0, texture = 0, aspiration = 0;
    float compliance = 0, cavityHz = 0, loading = 0;
};

class AnimalBody
{
  public:
    void configure(const Anatomy&, const Recruitment&, float inv, bool first) noexcept;
    float process(float turbulence) noexcept;
    float pitch() const noexcept { return primary; }
    float measured() const noexcept { return valve[0].measured; }
    float areaMM2() const noexcept { return meanArea; }
    float meanExcursion() const noexcept { return scaleArea > 0 ? meanArea / scaleArea : 0; }
    float contact() const noexcept { return meanContact; }
    float flowML() const noexcept { return flow; }
    float lungKPa() const noexcept { return pressure * .001f; }

  private:
    // Each valve has a muscular core and a compliant cover. Their relative
    // motion determines the convergent or divergent shape of the slit.
    struct Mass
    {
        float x = 0, v = 0, q = 0;
        void tune(float hz, float dt) noexcept;
        void move(float force, float drag) noexcept;
    };
    struct Valve
    {
        Mass body, cover;
        float servo = 1, measured = 0, time = 0, target = 0;
        void tune(float note, float ratio, float dt) noexcept;
        float open(float drop, float random, const AnimalBody& tissue) noexcept;
    } valve[2];
    // A lossy compliance and neck inertance exchange pressure with the slit.
    Mass sac;
    int factor = 1;
    struct LowPass
    {
        float b = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void design(float q, int factor) noexcept;
        float filter(float x) noexcept;
    } filter[3];
    float dt = 0, primary = 0, pressure = 0, supply = 0, recruitment = 0, adduction = 0;
    float gap = 0, wedge = 0, loss = 0, drag = 0, compliance = 0, gain = 0, jitter = 0;
    float sacLoss = 0, feedback = 0, coupling = 0, twin = 0, aspiration = 0, slit = 0;
    float flowScale = 0, reference = 1, scaleArea = 0, width = 0, response = 0;
    float meterRate = 0, meanArea = 0, meanContact = 0, flow = 0, mean = 0, dc = 0;
    float airPhase = 0;
};
} // namespace helio::fauna
