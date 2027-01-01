#pragma once
#include "AnimalBody.h"
#include "Singing.h"
#include <cstdint>

namespace helio
{
struct Stereo
{
    float l = 0, r = 0;
};
} // namespace helio
namespace helio::fauna
{
constexpr int human = 40, count = human + 1;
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
    // Retain all columns of the original profile descriptions in sound/Calls.inc.
    float effort, reflection, tube, direct;
    float resonance[3], gain[3], q[3];
    float noise, jitter, shake, depth, output;
    float shading, cavity, loading, jump;
};
const Call& animal(int id) noexcept;
Gesture gesture(int id, float position) noexcept;

struct Controls
{
    int species = 0, borrow = 0;
    float rate = 1, cross = 0, pressure = 1, contour = 1, variation = .5f, colour = 0;
    float voicing = 1, breathDrive = 1;
    Song song;
    Anatomy anatomy;
};
struct Status
{
    float hz = 0, glottisArea = 0, tissueHz = 0, contactRatio = 0;
    float organFlow = 0, organPressure = 0;
};

class Voice
{
  public:
    void reset() noexcept { *this = {}; }
    void update(const Controls&, float frequency, float inverseRate, float velocity, uint32_t seed,
                bool release) noexcept;
    Stereo next() noexcept;
    float meanExcursion() const noexcept { return organ.meanExcursion(); }
    Status status() const noexcept;

  private:
    Singer singer;
    AnimalBody organ;
    bool running = false;
    uint32_t random = 1;
};
} // namespace helio::fauna
