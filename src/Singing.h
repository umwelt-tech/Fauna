#pragma once
#include "Field.h"
#include <cstdint>

namespace helio::fauna
{
struct Call;
struct Gesture;
struct Controls;

// Parameters used only for sustained singing. The original call, donor
// curves and the two editable lanes survive a switch in either direction.
struct Song
{
    bool enabled = false;
    float tension = 0, closure = 0, posture = 0, track = .67f;
    float flutter = .39f, drift = 6, vibrato = 15, speed = 5.4f, delay = .33f;
    float onset = .074f, scoop = -48, end = .22f, drop = -76, slur = .105f;
    float breath = .46f, period = 4.7f, fine = 0;
    float accent = .82f, body = .64f, focus = 0;
    int key = -1;
    bool portamento = false;
    Field field;
};

struct SongFrame
{
    float passage = 0, side = 0, radiation = 0, gain = 1;
    float effort = 0, closure = 0, throat = 0, aperture = 0;
    float variation = 0, drive = 0, tract = 1, tune = 0, flutter = 0;
    float breath = 0, vibrato = 0, attack = 0, release = 0;
};

// One continuous set of breath, fold and pitch states per *playing* voice.
// The source clock runs at the audio rate. These controls run every 16
// frames, independently of where the host chooses to split its buffers.
class Singer
{
  public:
    SongFrame move(const Controls& knobs, const Call& type, Gesture& gesture, float hz, float dt,
                   float velocity, std::uint32_t seed, bool releasing, bool initial) noexcept;

  private:
    std::uint32_t state = 1;
    float random() noexcept;
    int key = -1;
    float roll = 0, movement = 0, pull = 0, levelScale = 1;
    float previousHz = 0, elapsed = 0, age = 0, releasePhase = 0, onset = 0;
    float spring = 0, momentum = 0, settling = 0, touch = 0, fill = 0, tailPitch = 0;
    float airPhase = 0, vibratoPhase = 0, vibratoLevel = 0;
    float lung = 0, lip = 0, muscle = 0, shake = 0, rate = 0, timbre = 0, rough = 0;
    float slow = 0, mean = 0, velocity = 0, contact = 0, embouchure = 0, breath = 0;
    bool released = false;
};
} // namespace helio::fauna
