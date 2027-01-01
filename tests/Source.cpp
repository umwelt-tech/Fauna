#include "Ensemble.h"
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace
{
using namespace helio::fauna;

void check(bool condition, const char* message, int profile)
{
    if (!condition)
        throw std::runtime_error(std::string(animal(profile).name) + " " + message);
}

Controls sustained(int id)
{
    Controls c;
    c.species = id;
    c.anatomy = ::fauna::anatomy(id);
    c.anatomy.mix = .4f;
    c.anatomy.twin = .1f;
    c.anatomy.interval = 7;
    c.anatomy.feedback = .5f;
    c.anatomy.muscles.adduction = .52f;
    c.variation = c.song.vibrato = c.song.drift = 0;
    c.song.focus = c.anatomy.lock = 1;
    c.song.flutter = .2f;
    return c;
}

struct Measurement
{
    Status meter;
    double rms, fundamental;
};

Measurement render(const Controls& c, float note)
{
    constexpr int rate = 48000, frames = rate / 2;
    const double omega = 2 * std::numbers::pi * note / rate;
    Voice voice;
    double energy = 0, a = 0, b = 0;
    for (int i = 0; i < frames; ++i)
    {
        if (i % 16 == 0)
            voice.update(c, note, 1.f / rate, .79f, 834, false);
        auto x = voice.next().l;
        check(std::isfinite(x), "nonfinite glottal source", c.species);
        if (i >= frames / 2)
        {
            // Measure the emitted note independently of the tissue meter.
            energy += x * x;
            a += x * std::cos(i * omega);
            b += x * std::sin(i * omega);
        }
    }
    return {voice.status(), std::sqrt(energy / (frames / 2)),
            std::sqrt(2.) * std::hypot(a, b) / (frames / 2)};
}

void tuning()
{
    float worst = 0;
    for (int id = 0; id < count; ++id)
    {
        auto c = sustained(id);
        for (float note : {55.f, 261.6256f, 1046.502f, 4186.009f})
        {
            double last = 0;
            for (float pressure : {.3f, 1.f})
            {
                c.breathDrive = pressure;
                const auto m = render(c, note);
                float cents = std::abs(1200 * std::log2(m.meter.tissueHz / note));
                check(cents < 5, "fold tension failed to settle", id);
                check(m.rms > .01 && m.rms > last, "weak or unresponsive airflow", id);
                check(m.fundamental > .53 * m.rms, "lost played pitch in the emitted flow", id);
                last = m.rms;
                worst = std::max(worst, cents);
            }
        }
    }
    std::cout << "Worst settled tissue pitch error " << worst << " cents\n";
}

void recruitment()
{
    auto c = sustained(human);
    c.anatomy.twin = 0; // Measure closure of one slit without leakage from the second.
    c.anatomy.muscles.adduction = 0;
    const auto open = render(c, 220);
    c.anatomy.muscles.adduction = 1;
    const auto shut = render(c, 220);
    check(open.meter.glottisArea > shut.meter.glottisArea &&
              open.meter.contactRatio + .15f < shut.meter.contactRatio,
          "adduction should narrow the gap and increase contact", human);
    c.voicing = 0;
    const auto air = render(c, 220);
    check(air.meter.organFlow > 0 && air.meter.tissueHz == 0 && air.fundamental < .03 * open.fundamental,
          "abduction should allow air through without sustained phonation", human);
}

void motion()
{
    for (const float rate : {8000.f, 32000.f, 44100.f, 96000.f, 384000.f})
    {
        Voice voice;
        for (int k = 0; k < 4096; ++k)
        {
            // Stress the integration and relative tension controls, including
            // changes of anatomy and displacement scale on consecutive frames.
            auto c = sustained((k * 13) % count);
            c.anatomy.twin = (k % 7) / 6.f;
            c.anatomy.interval = float(k % 49 - 24);
            c.anatomy.feedback = c.anatomy.mix = (k & 4) ? 1.f : 0.f;
            c.anatomy.muscles.stretch = (k & 8) ? 1.f : 0.f;
            c.anatomy.muscles.adduction = (k & 16) ? 1.f : 0.f;
            c.pressure = (k & 32) ? 2.f : .2f;
            c.voicing = (k & 64) ? 1.f : 0.f;
            c.song.flutter = 1;
            voice.update(c, 8.f * std::exp2((k % 120) / 10.f), 1.f / rate, 1, 79, false);
            for (int i = 0; i < 16; ++i)
                check(std::abs(voice.next().l) < 10.f, "unstable valve under automation", c.species);
        }
    }
}
} // namespace

int main()
{
    tuning();
    recruitment();
    motion();
}
