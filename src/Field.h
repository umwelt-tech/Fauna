#pragma once
#include <array>
#include <cstdint>

namespace helio::fauna
{
struct Gesture;
struct Controls;
struct SongFrame;

struct Field
{
    float mix = 0.f;
    float inflection = 0;  // gesture into and out of the held note
    float position = .53f; // held vowel
    float motion = .82f;   // travel from attack, into the vowel, through release
    float time = .29f;
    float formants = .62f; // how much the resonances stay anchored in Hz
    float pace = 1.f;
    float spread = .82f; // measured aperiodicity around each harmonic
    float grain = .85f;  // periodic effort and turbulence
};

struct Spectrum
{
    static constexpr int frames = 33, partials = 32, bands = 8;
    float reference = 0, level = 0;
    std::array<float, partials> harmonics{}, cloud{};
    std::array<float, bands> turbulence{};
};

Spectrum measurement(int species, float position) noexcept;
const void* fieldData() noexcept;
std::size_t fieldBytes() noexcept;
float cadence(int species) noexcept;

class FieldVoice
{
  public:
    void reset() noexcept;
    float bend(const Controls&, const SongFrame&, float dt, bool released, bool initial) noexcept;
    void move(const Controls&, const Gesture&, const SongFrame&, float inv, float step, float valve,
              float force, float air, float effort, float texture, std::uint32_t seed, bool released,
              bool initial) noexcept;
    float sing(float original, float phase, float random) noexcept;
    float position() const noexcept { return place; }
    float pulse() const noexcept { return beat; }
    float amount() const noexcept { return blend; }
    bool enabled() const noexcept { return active; }

  private:
    using Notes = std::array<float, Spectrum::partials>;
    struct Filter
    {
        float a = 0, b = 0, scale = 0, z = 0, w = 0, gain = 0, slope = 0;
        void set(float hz) noexcept;
        float tick(float x) noexcept;
    };
    std::array<Filter, Spectrum::bands> filters{};
    struct Scatter
    {
        float first = 0, second = 0;
        float move(float decay, float kick, float random) noexcept;
    };
    std::array<Scatter, Spectrum::partials> radial{}, transverse{};
    Notes old{}, change{}, side{}, rotate{};
    std::uint32_t stream = 1;
    float variation() noexcept;
    float delta = 0, departure = 0;
    float place = 0, exit = 0, age = 0;
    float blend = 0, increment = 0, noiseX = 0, noiseY = 0;
    float beat = 0, fast = 0, turn = 0, slide = 0;
    float flutter = 0, direction = 0;
    int count = 0, target = 0, note = -1;
    bool active = false, ending = false;
};
} // namespace helio::fauna
