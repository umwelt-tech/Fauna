#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace helio::fauna
{
// The first six muscle channels follow mammalian CT, TA, LCA, IA, PCA,
// and right-side bias, or paired vS, dTB and vTB drives in a songbird.
struct Muscles
{
    float blend = 0, stretch = .42f, body = .40f, rotation = .48f, adduction = .46f;
    float abduction = .15f, opposite = .5f, hyoid = .5f, tongue = .5f;
    float throat = .5f, shear = .5f, variation = .28f;
};

// Effective dimensions of a single animal, in mm, kPa and mL.
// No species lookup in the sound path. A gesture and a body can be exchanged independently.
struct Anatomy
{
    float mix = 0;
    bool bird = false;
    float fold = 16, stress = 45, gap = .15f, pressure = 1.2f, damping = .32f, lock = 1;
    float length = 245, bore = 22, outlet = 19, nose = 310, port = .18f;
    float volume = .75f, beak = 2.3f, wall = .32f, feedback = .75f;
    float twin = 0, interval = 4, motion = .65f;

    // Effort-dependent mechanics, the upper air jet and far-field projection.
    float pads = 0, cycle = 0, whistle = 0, jetLength = 12, follow = 0, drop = 0;
    float tune = 0, head = 120, angle = 0;

    Muscles muscles{};

    float naturalHz() const noexcept;
    float pressurePitch(float kPa) const noexcept;
    float cavityHz() const noexcept;
};

// A body and two cover margins per fold. Mammalian folds share one gap.
// Each side of a bird instead operates a separate bronchial valve.
class Tissue
{
  public:
    void set(Anatomy&, float frame, float dt, float hz, float closure, float gape, bool start,
             bool first = true) noexcept;
    float tick(float pressure, float back, float noise, float slit) noexcept;
    float measured() const noexcept { return side[0].measured; }
    float length() const noexcept { return lengthMM; }
    float areaMM2() const noexcept { return meanArea; }
    float contact() const noexcept { return meanContact; }
    float fraction() const noexcept { return drive.blend; }
    float rightPitch() const noexcept { return side[1].measured; }
    const Muscles& activation() const noexcept { return drive; }
    float restingPitch() const noexcept { return equilibriumHz; }

  private:
    float equilibriumHz = 0;
    struct Fold
    {
        // Transverse displacements in units of the resting fold excursion.
        float lower = .026f, upper = -.017f, core = 0, vl = 0, vu = 0, vc = 0;
        float front = 0, rear = 0, step = 0, target = 0;
        float phaseTime = 0, measured = 0, servo = 1;
        void move(float load, float push, float stopL, float stopU, float noise,
                  const Tissue& tissue) noexcept;
        void tune(float note, float dt, float initial, bool reset, float lock) noexcept;
    } side[2];
    struct Slit
    {
        float lower, upper, lowContact, highContact, closed;
        float opening() const noexcept { return std::min(lower, upper); }
    };
    Slit measure(float lo, float hi, float front, float rear) const noexcept;
    Muscles drive;
    float sampleTime = 0, subTime = 0, lengthMM = 0, scaleArea = 0, damping = 0, stiffness = 0;
    float pressureScale = 0, coupling = 0, body = 0, pads = 0, mixRight = 0;
    float airSupply = 0, flowLoad = 0, elongation = 1, reservoir = 0, valveRate = 0, bronchus = 0;
    float meanArea = 0, meanContact = 0, meterRate = 0, imbalance = 0, pitchNoise = 0;
    bool bird = false;
    int steps = 1;
};

struct Specimen
{
    const char* name;
    int species;
    Anatomy body;
};
extern const std::array<Specimen, 6> specimens;

// Radiation for a listener at a given angle. The aperture is a small-ka
// circular piston approximation followed by a frequency-dependent head shadow.
class Radiation
{
  public:
    void set(float headMM, float apertureMM, float degrees, float fs, bool first) noexcept;
    float project(float pressure) noexcept;
    float response(float hz, float fs) const noexcept;

  private:
    float shadow = 1, opening = 1, u = 0, v = 0, w = 0;
};

// Travelling pressure waves in Pa. The length of each outlet includes the
// common pharynx. For a bird, "length" is the entire trachea to the OEC.
class Airway
{
  public:
    static constexpr float speed = 350, density = 1.14f;
    void set(const Anatomy&, float sampleRate, int ticks, bool initial) noexcept;
    static float matchedVolume(const Anatomy&, float hz, float sampleRate) noexcept;
    float incoming() const noexcept;
    float transmit(float outgoing) noexcept;
    // Transfer magnitude of this stationary tract only, for the editor.
    // Frequency is expressed in cycles per internal sample.
    double response(double frequency) const noexcept;

  private:
    template <unsigned N> struct Line
    {
        float samples[N]{};
        float read(float delay, unsigned head, unsigned used) const noexcept
        {
            static_assert(!(N & (N - 1)));
            unsigned n = unsigned(delay);
            if (used < n)
                return 0;
            float a = samples[(head - n) & (N - 1)];
            float b = used > n ? samples[(head - n - 1) & (N - 1)] : 0;
            return a + (b - a) * (delay - n);
        }
        void write(float p, unsigned head) noexcept { samples[head & (N - 1)] = p; }
    };
    struct Delay
    {
        float value = 0, step = 0;
        void set(float target, int ticks, bool initial) noexcept;
        void tick() noexcept { value += step; }
    } early, oral, nasal;
    // Four sections of adjustable cross section on the oral path or
    // trachea. Power-normalised junctions preserve energy at area changes.
    struct Tube
    {
        Line<256> forward[4], backward[4];
        Delay length;
        float reflection[3]{}, transmission[3]{}, blend = 0;
        unsigned frames = 0;
        float front(unsigned head) const noexcept { return forward[3].read(length.value, head, frames); }
        float back(unsigned head) const noexcept { return backward[0].read(length.value, head, frames); }
        void tick(unsigned head, float input, float returned) noexcept;
        void set(const Anatomy&, float samples, int ticks, bool first) noexcept;
    } shaped;
    Line<2048> upward, downward;
    Line<4096> mouth, nares;
    unsigned head = 0, used = 0;
    bool bird = false;
    float loss = 0, lip = 0, nose = 0, s0 = 0, s1 = 0, s2 = 0;
    float cavity = 0, jet = 0, a = 0, b = 0, resistance = 0, inverse = 0;
};

class AnimalBody
{
  public:
    // Exactly one update per sixteen host samples. No allocations on note changes.
    void configure(const Anatomy&, float inv, float hz, float pressureScale, float gape, float closure,
                   bool first) noexcept;
    float process(float noise, float air, float injection) noexcept;
    bool active() const noexcept { return running; }
    float amount() const noexcept { return mix; }
    bool mechanical() const noexcept { return biomechanical; }
    const Tissue& tissue() const noexcept { return muscles; }
    float pitch() const noexcept { return primary; }
    float flowML() const noexcept { return flow; }
    float lungKPa() const noexcept { return pressure * .001f; }
    float jetHz() const noexcept { return jetPitch; }
    float extensionMM() const noexcept { return extension; }
    float chamberML() const noexcept { return chamber; }
    float audibleFlow() const noexcept { return flow * direction; }
    bool syrinx() const noexcept { return geometry.bird; }

  private:
    struct Reed
    {
        // Displacement and velocity / angular frequency, in half-gap units.
        float x = .055f, v = 0, c = 1, s = 0, gain = 0;
        void tune(float hz, float dt) noexcept;
        float open(float growth, float offset, float phaseLag, float seed, float pads = 0) noexcept;
    } reeds[2];
    struct LowPass
    {
        float b = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void design(float q, int factor) noexcept;
        float filter(float x) noexcept;
    } filter[3];
    Anatomy geometry;
    Tissue muscles;
    bool biomechanical = false;
    Airway tract;
    Radiation field;
    Reed whistle;
    float jetPitch = 0, jetFlow = 0, jetRate = 0, jetGrowth = 0, jetDepth = 0;
    float breathing = 0, direction = 1, directionStep = 0, driveSign = 1;
    float extension = 0, chamber = 0;
    void articulation(Anatomy&, float dt, float gape, float supply, bool start) noexcept;
    float airJet(float w, float back, float seed) noexcept;
    int factor = 1;
    bool running = false;
    float mix = 0, mixStep = 0, target = 0, primary = 0, pressure = 0, threshold = 0;
    float slit = 0, gap = 0, lag = 0, volumeScale = 0, flow = 0;
    float mean = 0, dc = 0, colour = 0, smooth = 0, meterRate = 0;
    float radiation = 0, sourceTrim = 1;
};
} // namespace helio::fauna
