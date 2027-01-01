#include "Exciter.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
using fauna::Exciter;
using fauna::Organ;
void check(bool ok, const char* reason)
{
    if (!ok)
        throw std::runtime_error(reason);
}
struct Result
{
    std::vector<float> wave;
    float movement = 0;
    float contact = 0;
    float flow = 0;
    float energy = 0;
};
Result render(Organ type, int rate, float pressure, float size = .5f, float tension = .5f, float pulse = .5f)
{
    // Identical controller, pitch and anatomy upstream of every mechanism.
    // Switching only the source must change the waveform.
    helio::fauna::Controls controls;
    controls.pressure = pressure;
    controls.anatomy.motion = .9f;
    Exciter source;
    Result result;
    result.wave.resize(rate / 2);
    for (int i = 0; i < rate / 2; ++i)
    {
        if (i % 16 == 0)
            source.update(type, controls, 220, 1.f / rate, .72f, 123, false, size, tension, pulse);
        const float value = source.next();
        check(std::isfinite(value) && std::abs(value) < 8, "unstable source");
        result.wave[i] = value;
        if (i > rate / 5)
        {
            auto reading = source.status();
            check(std::isfinite(reading.organFlow) && std::isfinite(reading.glottisArea), "invalid reading");
            check(source.movement() >= 0 && source.movement() <= 1 && source.impact() >= 0 &&
                      source.impact() <= 1,
                  "invalid movement");
            result.flow += reading.organFlow;
            result.energy += value * value;
            result.movement += source.movement();
            result.contact += source.impact();
        }
    }
    return result;
}
// Project the sustained samples onto a small band around A3. Allow the
// instantaneous pitch to move, but require a real pitched component in the
// waveform, independently of the source's reported target frequency.
double pitchEnergy(const Result& result)
{
    double peak = 0;
    constexpr int start = 9601, length = 24000 - start;
    for (int hz = 214; hz <= 226; ++hz)
    {
        double x = 0, y = 0;
        for (int i = 0; i < length; ++i)
        {
            const double phase = 2 * std::numbers::pi * hz * i / 48000;
            x += std::cos(phase) * result.wave[start + i];
            y += std::sin(phase) * result.wave[start + i];
        }
        peak = std::max(peak, 2 * (x * x + y * y) / length);
    }
    return peak;
}
float difference(const Result& a, const Result& b)
{
    float sum = 0;
    for (size_t i = 0; i < a.wave.size(); ++i)
    {
        float delta = a.wave[i] - b.wave[i];
        sum += delta * delta;
    }
    return sum / a.wave.size();
}
} // namespace

int main()
{
    check(render(Organ::Off, 48000, 1).energy == 0, "disconnected source audible");
    std::vector<Result> active;
    for (auto type :
         {Organ::Larynx, Organ::Syrinx, Organ::Baleen, Organ::Nasal, Organ::File, Organ::Tymbal, Organ::Wing})
    {
        auto quiet = render(type, 48000, 0);
        check(std::all_of(quiet.wave.begin(), quiet.wave.end(), [](float x) { return x == 0; }),
              "unpowered source audible");
        auto sound = render(type, 48000, .9f);
        check(sound.movement > 1 && sound.energy > .1f, "no sustained vibration");
        check(pitchEnergy(sound) > .12 * sound.energy, "pitch missing from radiated signal");
        check((type >= Organ::File) ? sound.flow == 0 : sound.flow > 0, "unexpected airflow");
        for (auto& previous : active)
            check(difference(previous, sound) > .00001f, "indistinguishable mechanisms");
        check(difference(sound, render(type, 48000, .9f)) == 0, "non-repeatable mechanics");
        check(difference(sound, render(type, 48000, .9f, .85f)) > 1e-8f, "size has no effect");
        check(difference(sound, render(type, 48000, .9f, .5f, .84f)) > 1e-8f, "tension has no effect");
        check(difference(sound, render(type, 48000, .9f, .5f, .5f, .91f)) > 1e-8f, "pulse has no effect");
        for (int rate : {8000, 192000})
        {
            check(render(type, rate, 1, 0, 0, 0).energy > .01f, "lower settings silent");
            check(render(type, rate, 1, 1, 1, 1).energy > .01f, "upper settings silent");
        }
        active.push_back(std::move(sound));
    }
    auto open = render(Organ::Nasal, 48000, 1, .5f, .5f, .08f);
    auto closed = render(Organ::Nasal, 48000, 1, .5f, .5f, .93f);
    check(closed.contact > open.contact + 1000 && closed.flow < open.flow,
          "lip preload failed to narrow jet");

    // Removing an organ must discard its energy, including resonant tails.
    Exciter organ;
    helio::fauna::Controls controls;
    for (int i = 0; i < 8192; ++i)
    {
        if (i % 16 == 0)
            organ.update(Organ((i / 256) % 8), controls, 330, 1.f / 48000, 1, 7, false, .5f, .5f, .5f);
        float wave = organ.next();
        check(std::isfinite(wave), "nonfinite after swap");
        if ((i / 256) % 8 == 0)
            check(wave == 0 && organ.movement() == 0, "detached organ still active");
    }
    std::cout
        << "Passed seven excitation mechanisms, control response, pressure, sample rates and switching\n";
}
